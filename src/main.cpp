#include "app/Application.hpp"

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int nCmdShow) {
    mei::app::Application app;
    return app.Run(hInstance, nCmdShow);
}
