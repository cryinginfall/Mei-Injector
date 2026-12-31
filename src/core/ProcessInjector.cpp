#include "core/ProcessInjector.hpp"

#include <TlHelp32.h>
#include <Aclapi.h>
#include <Sddl.h>
#include <filesystem>

namespace mei::core {

DWORD ProcessInjector::FindProcessId(const std::wstring& processName) {
    if (processName.empty()) {
        return 0;
    }

    DWORD procId = 0;
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) {
        return 0;
    }

    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);

    if (Process32FirstW(snapshot, &entry)) {
        do {
            if (_wcsicmp(entry.szExeFile, processName.c_str()) == 0) {
                procId = entry.th32ProcessID;
                break;
            }
        } while (Process32NextW(snapshot, &entry));
    }

    CloseHandle(snapshot);
    return procId;
}

bool ProcessInjector::GrantAppContainerAccess(const std::wstring& filePath) {
    PSECURITY_DESCRIPTOR securityDescriptor = nullptr;
    ACL* currentDacl = nullptr;
    ACL* newDacl = nullptr;
    PSID appPackagesSid = nullptr;
    bool ok = false;

    if (GetNamedSecurityInfoW(
            filePath.c_str(),
            SE_FILE_OBJECT,
            DACL_SECURITY_INFORMATION,
            nullptr,
            nullptr,
            &currentDacl,
            nullptr,
            &securityDescriptor) == ERROR_SUCCESS) {
        // S-1-15-2-1 = ALL APPLICATION PACKAGES (required for UWP targets)
        if (ConvertStringSidToSidW(L"S-1-15-2-1", &appPackagesSid) && appPackagesSid != nullptr) {
            EXPLICIT_ACCESSW explicitAccess{};
            explicitAccess.grfAccessPermissions = GENERIC_READ | GENERIC_EXECUTE;
            explicitAccess.grfAccessMode = SET_ACCESS;
            explicitAccess.grfInheritance = SUB_CONTAINERS_AND_OBJECTS_INHERIT;
            explicitAccess.Trustee.TrusteeForm = TRUSTEE_IS_SID;
            explicitAccess.Trustee.TrusteeType = TRUSTEE_IS_WELL_KNOWN_GROUP;
            explicitAccess.Trustee.ptstrName = reinterpret_cast<wchar_t*>(appPackagesSid);

            if (SetEntriesInAclW(1, &explicitAccess, currentDacl, &newDacl) == ERROR_SUCCESS) {
                if (SetNamedSecurityInfoW(
                        const_cast<wchar_t*>(filePath.c_str()),
                        SE_FILE_OBJECT,
                        DACL_SECURITY_INFORMATION,
                        nullptr,
                        nullptr,
                        newDacl,
                        nullptr) == ERROR_SUCCESS) {
                    ok = true;
                }
            }
        }
    }

    if (appPackagesSid) {
        LocalFree(appPackagesSid);
    }
    if (newDacl) {
        LocalFree(newDacl);
    }
    if (securityDescriptor) {
        LocalFree(securityDescriptor);
    }

    return ok;
}

InjectResult ProcessInjector::InjectDll(const std::wstring& processName, const std::wstring& dllPath) {
    InjectResult result{};
    result.processId = FindProcessId(processName);
    if (result.processId == 0) {
        result.status = InjectStatus::ProcessNotFound;
        return result;
    }

    std::error_code ec;
    if (dllPath.empty() || !std::filesystem::exists(dllPath, ec) || !std::filesystem::is_regular_file(dllPath, ec)) {
        result.status = InjectStatus::InvalidDllPath;
        return result;
    }

    GrantAppContainerAccess(dllPath);

    HANDLE process = OpenProcess(PROCESS_ALL_ACCESS, FALSE, result.processId);
    if (!process || process == INVALID_HANDLE_VALUE) {
        result.status = InjectStatus::OpenProcessFailed;
        return result;
    }

    const size_t pathBytes = (dllPath.size() + 1) * sizeof(wchar_t);
    void* remoteBuffer = VirtualAllocEx(process, nullptr, pathBytes, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!remoteBuffer) {
        CloseHandle(process);
        result.status = InjectStatus::AllocFailed;
        return result;
    }

    if (!WriteProcessMemory(process, remoteBuffer, dllPath.c_str(), pathBytes, nullptr)) {
        VirtualFreeEx(process, remoteBuffer, 0, MEM_RELEASE);
        CloseHandle(process);
        result.status = InjectStatus::WriteMemoryFailed;
        return result;
    }

    auto loadLibraryAddr = reinterpret_cast<LPTHREAD_START_ROUTINE>(
        GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "LoadLibraryW"));

    HANDLE remoteThread = CreateRemoteThread(process, nullptr, 0, loadLibraryAddr, remoteBuffer, 0, nullptr);
    if (!remoteThread) {
        VirtualFreeEx(process, remoteBuffer, 0, MEM_RELEASE);
        CloseHandle(process);
        result.status = InjectStatus::RemoteThreadFailed;
        return result;
    }

    CloseHandle(remoteThread);
    CloseHandle(process);
    result.status = InjectStatus::Success;
    return result;
}

} // namespace mei::core
