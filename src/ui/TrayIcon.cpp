#include "ui/TrayIcon.hpp"
#include "resource.h"

namespace mei::ui {

TrayIcon::~TrayIcon() {
    Remove();
}

bool TrayIcon::Initialize(HWND ownerHwnd, const std::wstring& tooltip) {
    if (m_added) {
        return true;
    }

    m_nid = {};
    m_nid.cbSize = sizeof(NOTIFYICONDATAW);
    m_nid.hWnd = ownerHwnd;
    m_nid.uID = 1;
    m_nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    m_nid.uCallbackMessage = WM_TRAY_CALLBACK;
    m_nid.hIcon = LoadIconW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDI_MEI_APP));
    wcsncpy_s(m_nid.szTip, tooltip.c_str(), _TRUNCATE);

    m_added = Shell_NotifyIconW(NIM_ADD, &m_nid) == TRUE;
    return m_added;
}

void TrayIcon::ShowBalloon(const std::wstring& title, const std::wstring& message) {
    if (!m_added) {
        return;
    }

    m_nid.uFlags = NIF_INFO;
    m_nid.dwInfoFlags = NIIF_INFO;
    wcsncpy_s(m_nid.szInfoTitle, title.c_str(), _TRUNCATE);
    wcsncpy_s(m_nid.szInfo, message.c_str(), _TRUNCATE);
    Shell_NotifyIconW(NIM_MODIFY, &m_nid);
}

void TrayIcon::Remove() {
    if (m_added) {
        Shell_NotifyIconW(NIM_DELETE, &m_nid);
        m_added = false;
    }
}

} // namespace mei::ui
