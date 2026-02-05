@echo off
setlocal
cd /d "%~dp0"

echo [STEP 1] Setup Driver Service...
:: Stop and Delete old service if exists
sc stop ContainerVM >nul 2>&1
sc delete ContainerVM >nul 2>&1

:: Create new service pointing to our build
:: Using absolute path is safer for SC
set "DRIVER_PATH=%~dp0build_driver\ContainerVM.sys"
sc create ContainerVM type= kernel binPath= "%DRIVER_PATH%"
if %errorlevel% neq 0 (
    echo [ERROR] Failed to create service. Run as Administrator!
    pause
    exit /b
)

echo [STEP 2] Start Driver...
sc start ContainerVM
if %errorlevel% neq 0 (
    echo.
    echo [ERROR] Failed to start driver. 
    echo Common reasons:
    echo 1. You are not Administrator.
    echo 2. "Driver Signature Enforcement" is ON (Error 577).
    echo    Solution: Restart PC -> Advanced Boot Options -> Disable Driver Signature Enforcement.
    pause
    :: We continue anyway for Dashboard demo (Simulation Mode)
) else (
    echo [SUCCESS] Driver is LOADED into Kernel Memory!
)

echo [STEP 3] Generate Test Payload...
:: Re-running cmake build just to be sure
cmake --build build_msvc --config Release --target generate_bin >nul 2>&1
if exist "build_msvc\bin\Release\generate_bin.exe" (
    "build_msvc\bin\Release\generate_bin.exe"
    echo [OK] Payload valid: tests/test_payload.bin
) else (
    echo [WARN] generate_bin.exe not found. Using pre-existing payload if any.
)

echo [STEP 4] Launch Dashboard...
echo.
echo === INSTRUCTIONS ===
echo 1. In Dashboard, press '1' to Connect to Driver.
echo    (If Driver failed to load, verify Simulation Mode prompts).
echo 2. Press '5' to Load File. Enter path: tests/test_payload.bin
echo 3. Press '2' to Create Container (e.g. 1024 MB).
echo 4. Press '3' to Start VM.
echo 5. Watch DebugView (DbgView.exe) to see "ContainerVM: HELLO..." from Kernel!
echo ====================
echo.
pause

"build_msvc\bin\Release\cvm_dashboard.exe"
