#pragma once

#include "core/ConfigStore.hpp"
#include "ui/TrayIcon.hpp"

#include <windows.h>
#include <gdiplus.h>
#include <atomic>
#include <string>
#include <thread>

namespace mei::ui {

class MainWindow {
public:
    MainWindow() = default;
    ~MainWindow();

    bool Create(HINSTANCE hInstance, int nCmdShow);
    HWND GetHwnd() const { return m_hwnd; }

private:
    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    LRESULT HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam);

    void OnCreate();
    void OnPaint();
    void OnMouseMove(int x, int y);
    void OnLButtonDown(int x, int y);
    void OnLButtonUp(int x, int y);
    void OnDestroy();

    void ExecuteInject();
    void ExecuteHideToTray();
    void ExecuteSelectDll();
    void ToggleCustomTarget();
    void ToggleAutoInject();

    void StartAutoInjectWorker();
    void StopAutoInjectWorker();
    void SaveCurrentConfig();
    void SetStatusText(const std::wstring& text);

    enum class HitZone {
        None,
        TitleBar,
        BtnMinimize,
        BtnMaximize,
        BtnClose,
        ToggleCustom,
        ToggleAuto,
        BtnHide,
        BtnSelect,
        BtnInject
    };

    HitZone HitTest(int x, int y) const;

    HWND m_hwnd = nullptr;
    HWND m_targetEdit = nullptr;
    HWND m_delayEdit = nullptr;
    HWND m_dllPathEdit = nullptr;
    HFONT m_uiFont = nullptr;
    HFONT m_badgeFont = nullptr;
    HBRUSH m_inputBgBrush = nullptr;
    HBRUSH m_badgeBgBrush = nullptr;

    core::ConfigStore m_configStore;
    core::InjectorConfig m_config;
    TrayIcon m_trayIcon;

    bool m_autoInject = false;
    std::atomic<bool> m_autoInjectRunning{ false };
    std::thread m_autoInjectThread;

    HitZone m_hoverZone = HitZone::None;
    HitZone m_pressedZone = HitZone::None;
    bool m_trackingMouse = false;

    std::wstring m_statusText = L"Version 1.0 | github.com/cryinginfall";
};

} // namespace mei::ui
