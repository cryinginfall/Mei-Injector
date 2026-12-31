#include "core/ConfigStore.hpp"

#include <windows.h>
#include <algorithm>
#include <cwctype>
#include <filesystem>
#include <fstream>

namespace mei::core {

namespace {
std::wstring ToLower(std::wstring value) {
    std::transform(value.begin(), value.end(), value.begin(), [](wchar_t ch) {
        return static_cast<wchar_t>(std::towlower(ch));
    });
    return value;
}

std::wstring Trim(const std::wstring& s) {
    const size_t start = s.find_first_not_of(L" \t\r\n");
    if (start == std::wstring::npos) {
        return L"";
    }
    const size_t end = s.find_last_not_of(L" \t\r\n");
    return s.substr(start, end - start + 1);
}
} // namespace

ConfigStore::ConfigStore() {
    wchar_t exePath[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    std::filesystem::path dir = std::filesystem::path(exePath).parent_path();
    m_configPath = (dir / L"config.txt").wstring();
}

bool ConfigStore::Load(InjectorConfig& config) const {
    std::wifstream file(m_configPath);
    if (!file.is_open()) {
        return false;
    }

    std::wstring line;
    while (std::getline(file, line)) {
        line = Trim(line);
        if (line.empty() || line[0] == L'#') {
            continue;
        }
        const size_t eqPos = line.find(L'=');
        if (eqPos == std::wstring::npos) {
            continue;
        }

        const std::wstring key = Trim(line.substr(0, eqPos));
        const std::wstring val = Trim(line.substr(eqPos + 1));

        if (key == L"customTarget") {
            const std::wstring lower = ToLower(val);
            config.customTarget = (lower == L"true" || lower == L"1");
        } else if (key == L"targetProcess" && !val.empty()) {
            config.targetProcess = val;
        } else if (key == L"delaySeconds" && !val.empty()) {
            config.delaySeconds = val;
        } else if (key == L"dllPath") {
            config.dllPath = val;
        }
    }

    return true;
}

bool ConfigStore::Save(const InjectorConfig& config) const {
    std::wofstream file(m_configPath, std::ios::trunc);
    if (!file.is_open()) {
        return false;
    }

    file << L"# Mei Injector configuration\n";
    file << L"customTarget=" << (config.customTarget ? L"true" : L"false") << L"\n";
    file << L"targetProcess=" << config.targetProcess << L"\n";
    file << L"delaySeconds=" << config.delaySeconds << L"\n";
    file << L"dllPath=" << config.dllPath << L"\n";

    return true;
}

} // namespace mei::core
