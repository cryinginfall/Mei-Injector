# Mei Injector

A lightweight, pastel sakura-themed DLL injector for Windows written in C++20 using native Win32 and GDI+.

## Features

- **Sakura UI**: Custom-drawn frameless pastel pink interface with a minimalist sakura flower emblem.
- **Process Targeting**: Defaults to `minecraft.windows.exe` with an optional **Custom Target** toggle.
- **UWP Support**: Automatically grants `ALL APPLICATION PACKAGES` (`S-1-15-2-1`) read/execute permissions to the selected DLL before injection.
- **Auto Inject**: Configurable delay (in seconds) that watches for the target process and injects automatically.
- **System Tray**: **Hide Menu** minimizes the window to the system tray with a balloon notification; double-click the tray icon to restore.
- **Config Persistence**: Saves your target, delay, and DLL path in `config.txt` next to the executable.

## Building

### Visual Studio / MSBuild (Recommended)
Run `build.bat` from the project root, or open `MeiInjector.vcxproj` in Visual Studio and build **Release | x64**.

### CMake
```bat
cmake -S . -B build -A x64
cmake --build build --config Release
```

## License

MIT
