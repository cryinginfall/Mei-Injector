#include "ui/MainWindow.hpp"
#include "core/ProcessInjector.hpp"
#include "ui/SakuraRenderer.hpp"
#include "ui/Theme.hpp"
#include "resource.h"

#include <commdlg.h>
#include <dwmapi.h>
#include <windowsx.h>
#include <chrono>
#include <filesystem>

namespace mei::ui {

namespace {
constexpr wchar_t kWindowClassName[] = L"MeiInjectorMainWindowClass";
constexpr int kIdTargetEdit = 1001;
constexpr int kIdDelayEdit = 1002;
constexpr int kIdDllPathEdit = 1003;
constexpr UINT WM_MEI_AUTO_INJECT_DONE = WM_APP + 201;

const Gdiplus::RectF kRectBtnMinimize(354.0f, 8.0f, 30.0f, 30.0f);
const Gdiplus::RectF kRectBtnMaximize(386.0f, 8.0f, 30.0f, 30.0f);
const Gdiplus::RectF kRectBtnClose(418.0f, 8.0f, 32.0f, 30.0f);

const Gdiplus::RectF kRectTargetBox(22.0f, 62.0f, 416.0f, 36.0f);
const Gdiplus::RectF kRectToggleCustom(22.0f, 113.0f, 38.0f, 20.0f);
const Gdiplus::RectF kRectToggleAuto(235.0f, 113.0f, 38.0f, 20.0f);
const Gdiplus::RectF kRectDelayBadge(404.0f, 111.0f, 34.0f, 24.0f);

const Gdiplus::RectF kRectBtnHide(22.0f, 150.0f, 200.0f, 36.0f);
const Gdiplus::RectF kRectBtnSelect(238.0f, 150.0f, 200.0f, 36.0f);
const Gdiplus::RectF kRectDllBox(22.0f, 200.0f, 416.0f, 36.0f);
const Gdiplus::RectF kRectBtnInject(22.0f, 250.0f, 416.0f, 42.0f);
const Gdiplus::RectF kRectFooter(22.0f, 304.0f, 416.0f, 24.0f);

std::wstring GetWindowTextStr(HWND hwnd) {
    const int len = GetWindowTextLengthW(hwnd);
    if (len <= 0) {
        return L"";
    }
    std::wstring text(static_cast<size_t>(len) + 1, L'\0');
    GetWindowTextW(hwnd, text.data(), len + 1);
    text.resize(static_cast<size_t>(len));
    return text;
}
} // namespace

MainWindow::~MainWindow() {
    StopAutoInjectWorker();
    if (m_uiFont) DeleteObject(m_uiFont);
    if (m_badgeFont) DeleteObject(m_badgeFont);
    if (m_inputBgBrush) DeleteObject(m_inputBgBrush);
    if (m_badgeBgBrush) DeleteObject(m_badgeBgBrush);
}

bool MainWindow::Create(HINSTANCE hInstance, int nCmdShow) {
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = MainWindow::WindowProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = kWindowClassName;
    wc.hIcon = LoadIconW(hInstance, MAKEINTRESOURCEW(IDI_MEI_APP));
    wc.hIconSm = LoadIconW(hInstance, MAKEINTRESOURCEW(IDI_MEI_APP));

    if (!RegisterClassExW(&wc)) {
        return false;
    }

    const int screenW = GetSystemMetrics(SM_CXSCREEN);
    const int screenH = GetSystemMetrics(SM_CYSCREEN);
    const int posX = (screenW - Theme::WindowWidth) / 2;
    const int posY = (screenH - Theme::WindowHeight) / 2;

    m_hwnd = CreateWindowExW(
        WS_EX_APPWINDOW,
        kWindowClassName,
        L"Mei Injector",
        WS_POPUP | WS_MINIMIZEBOX | WS_SYSMENU,
        posX, posY, Theme::WindowWidth, Theme::WindowHeight,
        nullptr, nullptr, hInstance, this);

    if (!m_hwnd) {
        return false;
    }

    // Enable Windows 11 rounded corners when supported
    const DWORD cornerPref = 2; // DWMWCP_ROUND
    DwmSetWindowAttribute(m_hwnd, 33 /* DWMWA_WINDOW_CORNER_PREFERENCE */, &cornerPref, sizeof(cornerPref));

    ShowWindow(m_hwnd, nCmdShow);
    UpdateWindow(m_hwnd);
    return true;
}

LRESULT CALLBACK MainWindow::WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    MainWindow* self = nullptr;
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        self = static_cast<MainWindow*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->m_hwnd = hwnd;
    } else {
        self = reinterpret_cast<MainWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }

    if (self) {
        return self->HandleMessage(msg, wParam, lParam);
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

LRESULT MainWindow::HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE:
        OnCreate();
        return 0;

    case WM_PAINT:
        OnPaint();
        return 0;

    case WM_ERASEBKGND:
        return 1;

    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORSTATIC: {
        HDC hdc = reinterpret_cast<HDC>(wParam);
        HWND ctrl = reinterpret_cast<HWND>(lParam);
        if (ctrl == m_delayEdit) {
            SetTextColor(hdc, RGB(255, 255, 255));
            SetBkColor(hdc, RGB(255, 79, 154));
            return reinterpret_cast<LRESULT>(m_badgeBgBrush);
        }
        SetTextColor(hdc, RGB(46, 26, 35));
        SetBkColor(hdc, RGB(255, 246, 249));
        return reinterpret_cast<LRESULT>(m_inputBgBrush);
    }

    case WM_MOUSEMOVE:
        OnMouseMove(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
        return 0;

    case WM_MOUSELEAVE:
        m_trackingMouse = false;
        if (m_hoverZone != HitZone::None) {
            m_hoverZone = HitZone::None;
            InvalidateRect(m_hwnd, nullptr, FALSE);
        }
        return 0;

    case WM_LBUTTONDOWN:
        OnLButtonDown(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
        return 0;

    case WM_LBUTTONUP:
        OnLButtonUp(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
        return 0;

    case TrayIcon::WM_TRAY_CALLBACK:
        if (lParam == WM_LBUTTONDBLCLK) {
            ShowWindow(m_hwnd, SW_SHOW);
            SetForegroundWindow(m_hwnd);
        }
        return 0;

    case WM_MEI_AUTO_INJECT_DONE:
        m_autoInject = false;
        SetStatusText(L"Auto-Injected! | Version 1.0 | github.com/cryinginfall");
        InvalidateRect(m_hwnd, nullptr, FALSE);
        return 0;

    case WM_DESTROY:
        OnDestroy();
        PostQuitMessage(0);
        return 0;

    default:
        return DefWindowProcW(m_hwnd, msg, wParam, lParam);
    }
}

void MainWindow::OnCreate() {
    m_configStore.Load(m_config);

    m_uiFont = CreateFontW(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                           OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                           DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    m_badgeFont = CreateFontW(-13, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                              OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                              DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    m_inputBgBrush = CreateSolidBrush(RGB(255, 246, 249));
    m_badgeBgBrush = CreateSolidBrush(RGB(255, 79, 154));

    m_targetEdit = CreateWindowExW(
        0, L"EDIT", m_config.targetProcess.c_str(),
        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
        56, 71, 368, 20,
        m_hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdTargetEdit)), nullptr, nullptr);
    SendMessageW(m_targetEdit, WM_SETFONT, reinterpret_cast<WPARAM>(m_uiFont), TRUE);
    EnableWindow(m_targetEdit, m_config.customTarget ? TRUE : FALSE);

    m_delayEdit = CreateWindowExW(
        0, L"EDIT", m_config.delaySeconds.c_str(),
        WS_CHILD | WS_VISIBLE | ES_CENTER | ES_NUMBER,
        407, 114, 28, 18,
        m_hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdDelayEdit)), nullptr, nullptr);
    SendMessageW(m_delayEdit, WM_SETFONT, reinterpret_cast<WPARAM>(m_badgeFont), TRUE);
    SendMessageW(m_delayEdit, EM_SETLIMITTEXT, 2, 0);

    m_dllPathEdit = CreateWindowExW(
        0, L"EDIT", m_config.dllPath.c_str(),
        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
        34, 209, 392, 20,
        m_hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdDllPathEdit)), nullptr, nullptr);
    SendMessageW(m_dllPathEdit, WM_SETFONT, reinterpret_cast<WPARAM>(m_uiFont), TRUE);

    m_trayIcon.Initialize(m_hwnd, L"Double-Click to show Mei Injector");
}

void MainWindow::OnPaint() {
    PAINTSTRUCT ps{};
    HDC hdc = BeginPaint(m_hwnd, &ps);

    RECT rc{};
    GetClientRect(m_hwnd, &rc);
    const int w = rc.right - rc.left;
    const int h = rc.bottom - rc.top;

    HDC memDc = CreateCompatibleDC(hdc);
    HBITMAP memBmp = CreateCompatibleBitmap(hdc, w, h);
    HGDIOBJ oldBmp = SelectObject(memDc, memBmp);

    {
        Gdiplus::Graphics g(memDc);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);

        // Background gradient
        const Gdiplus::RectF fullRect(0.0f, 0.0f, static_cast<float>(w), static_cast<float>(h));
        Gdiplus::LinearGradientBrush bgBrush(fullRect, Theme::WindowBgTop, Theme::WindowBgBottom,
                                             Gdiplus::LinearGradientModeVertical);
        g.FillRectangle(&bgBrush, fullRect);

        // Title bar
        const Gdiplus::RectF titleRect(0.0f, 0.0f, static_cast<float>(w), static_cast<float>(Theme::TitleBarHeight));
        Gdiplus::SolidBrush titleBgBrush(Theme::TitleBarBg);
        g.FillRectangle(&titleBgBrush, titleRect);

        Gdiplus::Pen dividerPen(Theme::Divider, 1.0f);
        g.DrawLine(&dividerPen, 0.0f, static_cast<float>(Theme::TitleBarHeight),
                   static_cast<float>(w), static_cast<float>(Theme::TitleBarHeight));

        // Minimalist sakura emblem + title
        SakuraRenderer::DrawSakuraEmblem(g, 28.0f, 23.0f, 13.0f);

        Gdiplus::Font titleFont(L"Segoe UI", 12.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPoint);
        Gdiplus::SolidBrush titleTextBrush(Theme::TextPrimary);
        g.DrawString(L"Mei Injector", -1, &titleFont, Gdiplus::PointF(48.0f, 12.0f), &titleTextBrush);

        // Caption buttons
        if (m_hoverZone == HitZone::BtnMinimize) {
            SakuraRenderer::FillRoundedRect(g, kRectBtnMinimize, 6.0f, Theme::CaptionHover);
        }
        if (m_hoverZone == HitZone::BtnMaximize) {
            SakuraRenderer::FillRoundedRect(g, kRectBtnMaximize, 6.0f, Theme::CaptionHover);
        }
        if (m_hoverZone == HitZone::BtnClose) {
            SakuraRenderer::FillRoundedRect(g, kRectBtnClose, 6.0f, Theme::CloseHover);
        }

        Gdiplus::Pen capPen(Theme::TextPrimary, 1.3f);
        // Minimize
        g.DrawLine(&capPen, 363.0f, 23.0f, 375.0f, 23.0f);
        // Maximize
        g.DrawRectangle(&capPen, 395.0f, 17.0f, 12.0f, 12.0f);
        // Close
        Gdiplus::Pen closePen(m_hoverZone == HitZone::BtnClose ? Theme::TextWhite : Theme::TextPrimary, 1.4f);
        g.DrawLine(&closePen, 428.0f, 17.0f, 440.0f, 29.0f);
        g.DrawLine(&closePen, 440.0f, 17.0f, 428.0f, 29.0f);

        // Target Process Input Container
        SakuraRenderer::FillRoundedRect(g, kRectTargetBox, 10.0f, Theme::InputBg);
        SakuraRenderer::DrawRoundedRect(g, kRectTargetBox, 10.0f, Theme::InputBorder, 1.2f);
        SakuraRenderer::DrawFileIcon(g, 34.0f, 71.0f, 16.0f, Theme::TextMuted);

        // Toggles & Labels
        Gdiplus::Font labelFont(L"Segoe UI", 10.5f, Gdiplus::FontStyleRegular, Gdiplus::UnitPoint);
        Gdiplus::SolidBrush labelBrush(Theme::TextPrimary);

        SakuraRenderer::DrawToggleSwitch(g, kRectToggleCustom, m_config.customTarget);
        g.DrawString(L"Custom Target", -1, &labelFont, Gdiplus::PointF(68.0f, 113.0f), &labelBrush);

        SakuraRenderer::DrawToggleSwitch(g, kRectToggleAuto, m_autoInject);
        g.DrawString(L"Auto Inject", -1, &labelFont, Gdiplus::PointF(281.0f, 113.0f), &labelBrush);

        // Delay Badge
        SakuraRenderer::FillRoundedGradient(g, kRectDelayBadge, 7.0f, Theme::AccentStart, Theme::AccentEnd, true);

        // Hide Menu & Select Pill Buttons
        const bool hideHover = (m_hoverZone == HitZone::BtnHide);
        SakuraRenderer::FillRoundedGradient(
            g, kRectBtnHide, 18.0f,
            hideHover ? Theme::SecondaryHoverStart : Theme::SecondaryStart,
            hideHover ? Theme::SecondaryHoverEnd : Theme::SecondaryEnd);
        SakuraRenderer::DrawEyeOffIcon(g, 82.0f, 168.0f, 14.0f, Theme::TextWhite);
        Gdiplus::Font btnFont(L"Segoe UI", 10.5f, Gdiplus::FontStyleRegular, Gdiplus::UnitPoint);
        SakuraRenderer::DrawCenteredText(g, L"Hide Menu",
                                         Gdiplus::RectF(88.0f, 150.0f, 100.0f, 36.0f), btnFont, Theme::TextWhite);

        const bool selectHover = (m_hoverZone == HitZone::BtnSelect);
        SakuraRenderer::FillRoundedGradient(
            g, kRectBtnSelect, 18.0f,
            selectHover ? Theme::SecondaryHoverStart : Theme::SecondaryStart,
            selectHover ? Theme::SecondaryHoverEnd : Theme::SecondaryEnd);
        SakuraRenderer::DrawSelectIcon(g, 306.0f, 168.0f, 13.0f, Theme::TextWhite);
        SakuraRenderer::DrawCenteredText(g, L"Select",
                                         Gdiplus::RectF(314.0f, 150.0f, 80.0f, 36.0f), btnFont, Theme::TextWhite);

        // DLL Path Input Container
        SakuraRenderer::FillRoundedRect(g, kRectDllBox, 10.0f, Theme::InputBg);
        SakuraRenderer::DrawRoundedRect(g, kRectDllBox, 10.0f, Theme::InputBorder, 1.2f);

        // Primary Inject Button
        const bool injectHover = (m_hoverZone == HitZone::BtnInject);
        SakuraRenderer::FillRoundedGradient(
            g, kRectBtnInject, 14.0f,
            injectHover ? Theme::AccentHoverStart : Theme::AccentStart,
            injectHover ? Theme::AccentHoverEnd : Theme::AccentEnd, true);
        Gdiplus::Font injectFont(L"Segoe UI", 11.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPoint);
        SakuraRenderer::DrawCenteredText(g, L"Inject", kRectBtnInject, injectFont, Theme::TextWhite);

        // Footer
        Gdiplus::Font footerFont(L"Segoe UI", 9.0f, Gdiplus::FontStyleRegular, Gdiplus::UnitPoint);
        SakuraRenderer::DrawCenteredText(g, m_statusText, kRectFooter, footerFont, Theme::TextMuted);

        // Subtle outer border
        SakuraRenderer::DrawRoundedRect(g, Gdiplus::RectF(0.5f, 0.5f, w - 1.0f, h - 1.0f), 10.0f, Theme::Divider, 1.0f);
    }

    BitBlt(hdc, 0, 0, w, h, memDc, 0, 0, SRCCOPY);
    SelectObject(memDc, oldBmp);
    DeleteObject(memBmp);
    DeleteDC(memDc);

    EndPaint(m_hwnd, &ps);
}

MainWindow::HitZone MainWindow::HitTest(int x, int y) const {
    const float fx = static_cast<float>(x);
    const float fy = static_cast<float>(y);

    if (kRectBtnMinimize.Contains(fx, fy)) return HitZone::BtnMinimize;
    if (kRectBtnMaximize.Contains(fx, fy)) return HitZone::BtnMaximize;
    if (kRectBtnClose.Contains(fx, fy)) return HitZone::BtnClose;
    if (fy <= static_cast<float>(Theme::TitleBarHeight)) return HitZone::TitleBar;
    if (kRectToggleCustom.Contains(fx, fy)) return HitZone::ToggleCustom;
    if (kRectToggleAuto.Contains(fx, fy)) return HitZone::ToggleAuto;
    if (kRectBtnHide.Contains(fx, fy)) return HitZone::BtnHide;
    if (kRectBtnSelect.Contains(fx, fy)) return HitZone::BtnSelect;
    if (kRectBtnInject.Contains(fx, fy)) return HitZone::BtnInject;

    return HitZone::None;
}

void MainWindow::OnMouseMove(int x, int y) {
    if (!m_trackingMouse) {
        TRACKMOUSEEVENT tme{};
        tme.cbSize = sizeof(tme);
        tme.dwFlags = TME_LEAVE;
        tme.hwndTrack = m_hwnd;
        TrackMouseEvent(&tme);
        m_trackingMouse = true;
    }

    const HitZone zone = HitTest(x, y);
    if (zone != m_hoverZone) {
        m_hoverZone = zone;
        InvalidateRect(m_hwnd, nullptr, FALSE);
    }
}

void MainWindow::OnLButtonDown(int x, int y) {
    const HitZone zone = HitTest(x, y);
    if (zone == HitZone::TitleBar) {
        ReleaseCapture();
        SendMessageW(m_hwnd, WM_NCLBUTTONDOWN, HTCAPTION, 0);
        return;
    }
    m_pressedZone = zone;
}

void MainWindow::OnLButtonUp(int x, int y) {
    const HitZone zone = HitTest(x, y);
    if (zone != HitZone::None && zone == m_pressedZone) {
        switch (zone) {
        case HitZone::BtnMinimize:
            ShowWindow(m_hwnd, SW_MINIMIZE);
            break;
        case HitZone::BtnMaximize:
            ShowWindow(m_hwnd, IsZoomed(m_hwnd) ? SW_RESTORE : SW_MAXIMIZE);
            break;
        case HitZone::BtnClose:
            DestroyWindow(m_hwnd);
            break;
        case HitZone::ToggleCustom:
            ToggleCustomTarget();
            break;
        case HitZone::ToggleAuto:
            ToggleAutoInject();
            break;
        case HitZone::BtnHide:
            ExecuteHideToTray();
            break;
        case HitZone::BtnSelect:
            ExecuteSelectDll();
            break;
        case HitZone::BtnInject:
            ExecuteInject();
            break;
        default:
            break;
        }
    }
    m_pressedZone = HitZone::None;
}

void MainWindow::ExecuteInject() {
    const std::wstring target = GetWindowTextStr(m_targetEdit);
    const std::wstring dllPath = GetWindowTextStr(m_dllPathEdit);

    const core::InjectResult res = core::ProcessInjector::InjectDll(target, dllPath);
    switch (res.status) {
    case core::InjectStatus::Success:
        SetStatusText(L"Injected! (PID " + std::to_wstring(res.processId) + L")");
        SaveCurrentConfig();
        break;
    case core::InjectStatus::ProcessNotFound:
        SetStatusText(L"Process not found: " + target);
        break;
    case core::InjectStatus::InvalidDllPath:
        SetStatusText(L"Invalid DLL path selected");
        break;
    default:
        SetStatusText(L"Injection failed (check permissions)");
        break;
    }
}

void MainWindow::ExecuteHideToTray() {
    m_trayIcon.ShowBalloon(L"Mei Injector", L"Mei Injector is now hidden in your system tray");
    ShowWindow(m_hwnd, SW_HIDE);
}

void MainWindow::ExecuteSelectDll() {
    wchar_t fileBuf[MAX_PATH]{};
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = m_hwnd;
    ofn.lpstrFilter = L"Dynamic Link Library (*.dll)\0*.dll\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile = fileBuf;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrTitle = L"Select DLL to Inject";
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;

    if (GetOpenFileNameW(&ofn)) {
        SetWindowTextW(m_dllPathEdit, fileBuf);
        SaveCurrentConfig();
    }
}

void MainWindow::ToggleCustomTarget() {
    m_config.customTarget = !m_config.customTarget;
    EnableWindow(m_targetEdit, m_config.customTarget ? TRUE : FALSE);
    if (!m_config.customTarget) {
        SetWindowTextW(m_targetEdit, L"minecraft.windows.exe");
    }
    SaveCurrentConfig();
    InvalidateRect(m_hwnd, nullptr, FALSE);
}

void MainWindow::ToggleAutoInject() {
    m_autoInject = !m_autoInject;
    if (m_autoInject) {
        StartAutoInjectWorker();
    } else {
        StopAutoInjectWorker();
    }
    InvalidateRect(m_hwnd, nullptr, FALSE);
}

void MainWindow::StartAutoInjectWorker() {
    StopAutoInjectWorker();
    m_autoInjectRunning = true;

    const std::wstring target = GetWindowTextStr(m_targetEdit);
    const std::wstring dllPath = GetWindowTextStr(m_dllPathEdit);
    const std::wstring delayStr = GetWindowTextStr(m_delayEdit);
    int delaySec = 5;
    if (!delayStr.empty()) {
        try {
            delaySec = std::stoi(delayStr);
        } catch (...) {
            delaySec = 5;
        }
    }

    m_autoInjectThread = std::thread([this, target, dllPath, delaySec]() {
        while (m_autoInjectRunning) {
            if (core::ProcessInjector::FindProcessId(target) != 0) {
                for (int i = 0; i < delaySec * 10 && m_autoInjectRunning; ++i) {
                    std::this_thread::sleep_for(std::chrono::milliseconds(100));
                }
                if (!m_autoInjectRunning) {
                    break;
                }
                const auto res = core::ProcessInjector::InjectDll(target, dllPath);
                if (res.status == core::InjectStatus::Success) {
                    m_autoInjectRunning = false;
                    PostMessageW(m_hwnd, WM_MEI_AUTO_INJECT_DONE, 0, 0);
                    break;
                }
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(400));
        }
    });
}

void MainWindow::StopAutoInjectWorker() {
    m_autoInjectRunning = false;
    if (m_autoInjectThread.joinable()) {
        m_autoInjectThread.join();
    }
}

void MainWindow::SaveCurrentConfig() {
    m_config.targetProcess = GetWindowTextStr(m_targetEdit);
    m_config.delaySeconds = GetWindowTextStr(m_delayEdit);
    m_config.dllPath = GetWindowTextStr(m_dllPathEdit);
    m_configStore.Save(m_config);
}

void MainWindow::SetStatusText(const std::wstring& text) {
    m_statusText = text;
    InvalidateRect(m_hwnd, nullptr, FALSE);
}

void MainWindow::OnDestroy() {
    StopAutoInjectWorker();
    SaveCurrentConfig();
    m_trayIcon.Remove();
}

} // namespace mei::ui
