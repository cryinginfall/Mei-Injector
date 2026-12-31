# Mei Injector
A simple and lightweight Minecraft Bedrock Edition DLL injector

![Mei Injector](assets/preview.png)

#### Because PC viruses may use similar code to infect computers this might get recognized as a virus.
#### BUT this injector does not contain any viruses! Feel free to check the source!

## Features:
- Inject any DLL into a UWP process (defaults to MCBE for Windows)
- Automatically adds the "All Application Packages" permission to the DLL so UWP apps can load it
- Custom Target, Auto Inject with configurable delay, and System Tray support

## Troubleshooting:
VCRUNTIME140_1.dll not found:
1. Go to https://support.microsoft.com/en-us/help/2977003
2. Scroll down and download the x64: vc_redist.x64.exe
3. Run the exe and install it
4. Mei Injector should open now

#### Built with native Win32 & GDI+ (C++20).
