@echo off
setlocal
cd /d "%~dp0"
if /i "%~1"=="pack" (
  powershell.exe -NoProfile -ExecutionPolicy Bypass -File ArtTools\Pack-Changed.ps1 || exit /b 1
  set "profile=dev"
  goto sync
)
if /i "%~1"=="assets" goto sync
if not defined STEAM_SDK set "STEAM_SDK=..\.tools\sdk"
if not defined RAY_SRC set "RAY_SRC=vendor\raylib\src"
for /f "usebackq tokens=*" %%v in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%v"
if not defined VS set "VS=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools"
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul
set "tools=%VS%\Common7\IDE\CommonExtensions\Microsoft\CMake"
set "PATH=%tools%\CMake\bin;%tools%\Ninja;%PATH%"
set "profile=dev"
set "config=Debug"
if /i "%~1"=="release" (
  set "profile=release"
  set "config=Release"
) else if not "%~1"=="" if /i not "%~1"=="dev" (
  echo Usage: Build.cmd [dev^|assets^|pack^|release]
  exit /b 2
)
cmake -S . -B build\%profile% -G Ninja -DCMAKE_BUILD_TYPE=%config% "-DSTEAM_SDK:PATH=%STEAM_SDK%" "-DRAY_SRC:PATH=%RAY_SRC%" || exit /b 1
set "rebuild="
if /i "%~2"=="clean" set "rebuild=--clean-first"
cmake --build build\%profile% --parallel 4 %rebuild% || exit /b 1
:sync
if /i "%~1"=="assets" set "profile=dev"
powershell.exe -NoProfile -ExecutionPolicy Bypass -File Sync-Game.ps1 -Profile %profile% || exit /b 1
