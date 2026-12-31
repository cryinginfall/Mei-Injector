#include "app/Application.hpp"
#include "ui/MainWindow.hpp"

#include <gdiplus.h>

namespace mei::app {

int Application::Run(HINSTANCE hInstance, int nCmdShow) {
    Gdiplus::GdiplusStartupInput gdiplusStartupInput;
    ULONG_PTR gdiplusToken = 0;
    if (Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, nullptr) != Gdiplus::Ok) {
        return 1;
    }

    ui::MainWindow mainWindow;
    if (!mainWindow.Create(hInstance, nCmdShow)) {
        Gdiplus::GdiplusShutdown(gdiplusToken);
        return 1;
    }

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    Gdiplus::GdiplusShutdown(gdiplusToken);
    return static_cast<int>(msg.wParam);
}

} // namespace mei::app
