#pragma once

#include <windows.h>
#include <string>

namespace mei::core {

enum class InjectStatus {
    Success,
    ProcessNotFound,
    InvalidDllPath,
    OpenProcessFailed,
    AllocFailed,
    WriteMemoryFailed,
    RemoteThreadFailed
};

struct InjectResult {
    InjectStatus status = InjectStatus::ProcessNotFound;
    DWORD processId = 0;
};

class ProcessInjector {
public:
    static DWORD FindProcessId(const std::wstring& processName);
    static bool GrantAppContainerAccess(const std::wstring& filePath);
    static InjectResult InjectDll(const std::wstring& processName, const std::wstring& dllPath);
};

} // namespace mei::core
