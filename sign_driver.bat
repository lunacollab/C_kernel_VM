@echo off
setlocal
echo [SIGN] Self-Signing Driver...

:: Path to SignTool (Find it in WDK/SDK)
set "SIGNTOOL=C:\Program Files (x86)\Windows Kits\10\bin\10.0.26100.0\x64\signtool.exe"

if not exist "%SIGNTOOL%" (
    echo [ERROR] SignTool not found at %SIGNTOOL%
    echo Creating Self-Signed Cert requires MakeCert/SignTool usually.
    echo. 
    echo SKIP SIGNING IS OKAY IF "Shutdown -> F7 -> Disable Driver Signature Enforcement" IS USED.
    pause
    exit /b
)

:: Create a Test Certificate (Only needed once)
:: makecert -r -pe -ss PrivateCertStore -n "CN=ContainerVM Test Cert" container_vm.cer

:: Sign the Driver
"%SIGNTOOL%" sign /v /s PrivateCertStore /n "ContainerVM Test Cert" /t http://timestamp.digicert.com build_driver\ContainerVM.sys

if %errorlevel% neq 0 (
    echo [WARN] Failed to sign using certificate in store. 
    echo Trying ad-hoc signing (Test Sign)...
    "%SIGNTOOL%" sign /v /fd SHA256 /a build_driver\ContainerVM.sys
)

echo [DONE] Driver Signed (Hopefully). Try loading again.
pause
