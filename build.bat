@echo off
setlocal
cd /d "%~dp0"
echo =======================================================
echo   ABDRU220 (Roland U-220 / U-110 / CM-32P) - Build
echo =======================================================
call wasm\build_wasm.bat
if errorlevel 1 exit /b 1
call pnpm build
if errorlevel 1 exit /b 1
cmake -S dry -B build-dry
if errorlevel 1 exit /b 1
cmake --build build-dry --config Release --target ABDRU220_CLAP ABDRU220_VST3 ABDRU220_VST2 ABDRU220_Standalone ABDRU220_DrySmoke
if errorlevel 1 exit /b 1
build-dry\Release\ABDRU220_DrySmoke.exe
if errorlevel 1 exit /b 1
echo [OK] ABDRU220 Build Succeeded
exit /b 0
