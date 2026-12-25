@echo off
setlocal enabledelayedexpansion
where cl >nul 2>&1
if not errorlevel 1 goto :ready
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%I in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VCVARS=%%I\VC\Auxiliary\Build\vcvars64.bat"
if not defined VCVARS if exist "%ProgramFiles%\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%ProgramFiles%\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat"
if not defined VCVARS if exist "%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
if not defined VCVARS exit /b 1
call "!VCVARS!" >nul
:ready
if not exist "%~dp0out" mkdir "%~dp0out"
cl /nologo /std:c++17 /EHsc /O2 /W3 /I"%~dp0include" /Fo"%~dp0out\\" /Fe"%~dp0out\room_luxury_test.exe" "%~dp0room_luxury_test.cpp" /link d3d12.lib dxgi.lib d3dcompiler.lib dxguid.lib
if errorlevel 1 exit /b 1
if /i "%~1"=="--build" exit /b 0
"%~dp0out\room_luxury_test.exe" --out "%~dp0out" %*
exit /b %errorlevel%
