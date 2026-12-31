@echo off
setlocal

set "ROOT_DIR=%~dp0"
set "MSBUILD_EXE=msbuild"

where msbuild >nul 2>&1
if errorlevel 1 (
    for /f "usebackq delims=" %%I in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -property installationPath 2^>nul`) do (
        if exist "%%I\MSBuild\Current\Bin\MSBuild.exe" (
            set "MSBUILD_EXE=%%I\MSBuild\Current\Bin\MSBuild.exe"
        )
    )
)

"%MSBUILD_EXE%" "%ROOT_DIR%MeiInjector.vcxproj" /p:Configuration=Release /p:Platform=x64 /m /nologo
if errorlevel 1 (
    echo [Mei Injector] Build failed.
    exit /b 1
)

echo [Mei Injector] Build succeeded: "%ROOT_DIR%x64\Release\MeiInjector.exe"
endlocal
