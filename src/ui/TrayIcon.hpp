#pragma once

#include <windows.h>
#include <shellapi.h>
#include <string>

namespace mei::ui {

class TrayIcon {
public:
    static constexpr UINT WM_TRAY_CALLBACK = WM_APP + 101;

    TrayIcon() = default;
    ~TrayIcon();

    bool Initialize(HWND ownerHwnd, const std::wstring& tooltip);
    void ShowBalloon(const std::wstring& title, const std::wstring& message);
    void Remove();

private:
    NOTIFYICONDATAW m_nid{};
    bool m_added = false;
};

} // namespace mei::ui
