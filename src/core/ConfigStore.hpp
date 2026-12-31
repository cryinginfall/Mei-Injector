#pragma once

#include <string>

namespace mei::core {

struct InjectorConfig {
    bool customTarget = false;
    std::wstring targetProcess = L"minecraft.windows.exe";
    std::wstring delaySeconds = L"5";
    std::wstring dllPath;
};

class ConfigStore {
public:
    ConfigStore();

    bool Load(InjectorConfig& config) const;
    bool Save(const InjectorConfig& config) const;
    const std::wstring& GetConfigPath() const { return m_configPath; }

private:
    std::wstring m_configPath;
};

} // namespace mei::core
