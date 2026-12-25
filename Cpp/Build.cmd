@echo off
setlocal
cd /d "%~dp0"
powershell.exe -NoProfile -ExecutionPolicy Bypass -File ArtTools\Check-Assets.ps1 || exit /b 1
if not defined STEAM_SDK set "STEAM_SDK=..\.tools\sdk"
if not defined RAY_SRC set "RAY_SRC=vendor\raylib\src"
for /f "usebackq tokens=*" %%v in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%v"
if not defined VS set "VS=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools"
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul
if not exist build mkdir build
if not exist dist mkdir dist
if not exist build\ray.lib (
 cl /nologo /c /MT /O2 /MP4 /w /Fo:build\ /DPLATFORM_DESKTOP /DGRAPHICS_API_OPENGL_33 /D_CRT_SECURE_NO_WARNINGS /I"%RAY_SRC%" /I"%RAY_SRC%\external\glfw\include" "%RAY_SRC%\rcore.c" "%RAY_SRC%\rglfw.c" "%RAY_SRC%\rshapes.c" "%RAY_SRC%\rtextures.c" "%RAY_SRC%\raudio.c" "%RAY_SRC%\rtext.c" "%RAY_SRC%\rmodels.c" || exit /b 1
 lib /nologo /out:build\ray.lib build\r*.obj || exit /b 1
)
if not exist build\gui.lib (
 cl /nologo /c /MT /O2 /EHsc /MP4 /Fo:build\ vendor\imgui\*.cpp || exit /b 1
 lib /nologo /out:build\gui.lib build\imgui*.obj || exit /b 1
)
cl /nologo /wd4828 /MT /O2 /EHsc /std:c++20 /fp:strict /bigobj /utf-8 /D_CRT_SECURE_NO_WARNINGS /DNOMINMAX /Ivendor /Ivendor\imgui /I"%STEAM_SDK%\public" /I"%RAY_SRC%" /Fo:build\ /Fe:"dist\Teensie Dungeons.exe" main.cpp studio_launch.cpp "%RAY_SRC%\utils.c" build\ray.lib build\gui.lib "%STEAM_SDK%\redistributable_bin\win64\steam_api64.lib" user32.lib winmm.lib gdi32.lib shell32.lib opengl32.lib /link /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup || exit /b 1
copy /y "%STEAM_SDK%\redistributable_bin\win64\steam_api64.dll" dist\ >nul
echo 480>dist\steam_appid.txt
xcopy data dist\data\ /E /I /Y /Q
if not exist dist\licenses mkdir dist\licenses
copy /y vendor\imgui\LICENSE.txt dist\licenses\imgui-license.txt >nul
copy /y "%RAY_SRC%\..\LICENSE" dist\licenses\raylib-license.txt >nul
copy /y licenses\*-license.txt dist\licenses\ >nul
copy /y Guide.txt dist\ >nul
cl /nologo /MT /O2 /EHsc /std:c++20 /Fo:build\test_launcher.obj /Fe:"..\Teensie Dungeons.exe" test_launcher.cpp user32.lib /link /SUBSYSTEM:WINDOWS || exit /b 1



