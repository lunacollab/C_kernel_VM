@echo off
setlocal

echo [SETUP] ContainerVM Driver Build (Manual Method - Final Fix)
echo ------------------------------------------------

:: 1. Initialize Visual Studio Environment
if not exist "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" goto VSMissing
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"

:: 2. Set WDK Paths
set "KIT_ROOT=C:\Program Files (x86)\Windows Kits\10"
set "WDK_VER=10.0.26100.0"
set "KM_PATH=%KIT_ROOT%\Lib\%WDK_VER%\km"

echo [INFO] Using WDK Version: %WDK_VER%
echo [CHECK] Checking for Kernel Mode Libs at: "%KM_PATH%"

if not exist "%KM_PATH%" goto WDKMissing

echo [OK] Found 'km' directory.

:: 3. Create Build Output Directory
if not exist build_driver mkdir build_driver

:: 4. Assemble Glue Code (MASM)
echo.
echo [ASM] Assembling src\vmx_launch.asm...
ml64.exe /nologo /c /Fo"build_driver\vmx_launch.obj" src\vmx_launch.asm
if %errorlevel% neq 0 goto Fail

:: 5. Compile C Source Code (CL.exe)
echo [CC] Compiling Driver Source...

:: Compiler Flags:
:: /GS- : Buffer security check off
set "CFLAGS=/nologo /W4 /WX- /O2 /Oi /Oy- /GL /D _WIN64 /D _AMD64_ /D AMD64 /D KERNEL /D _KERNEL_MODE /D DEPRECATE_DDK_FUNCTIONS=1 /kernel /GS-"
set "INCLUDES=/I src\include /I "%KIT_ROOT%\Include\%WDK_VER%\km" /I "%KIT_ROOT%\Include\%WDK_VER%\shared" /I "%KIT_ROOT%\Include\%WDK_VER%\ucrt""

cl.exe %CFLAGS% %INCLUDES% /Fo"build_driver\\" /Fd"build_driver\\" /c src\driver.c src\vcpu.c src\ept.c src\vmcs_setup.c src\hypervisor.c src\handlers.c
if %errorlevel% neq 0 goto Fail

:: 6. Link Object Files (LINK.exe)
echo [LINK] Linking ContainerVM.sys...
set "LFLAGS=/nologo /DRIVER /ENTRY:DriverEntry /SUBSYSTEM:NATIVE /KERNEL /MACHINE:X64"
set "LIBS="%KIT_ROOT%\Lib\%WDK_VER%\km\x64\ntoskrnl.lib" "%KIT_ROOT%\Lib\%WDK_VER%\km\x64\hal.lib""

link.exe %LFLAGS% /OUT:build_driver\ContainerVM.sys %LIBS% build_driver\*.obj
if %errorlevel% neq 0 goto LinkFail

echo.
echo ========================================================
echo [SUCCESS] DRIVER BUILT SUCCESSFULLY!
echo Location: %CD%\build_driver\ContainerVM.sys
echo ========================================================
echo.
echo Next Steps:
echo 1. Open Administrator Command Prompt
echo 2. sc create ContainerVM type= kernel binPath= "%CD%\build_driver\ContainerVM.sys"
echo 3. sc start ContainerVM
echo.
pause
exit /b 0

:LinkFail
echo [FAIL] Linking failed. Check for missing libraries.
pause
exit /b 1

:Fail
echo [FAIL] Build failed. Review error messages above.
pause
exit /b 1

:VSMissing
echo [ERROR] Visual Studio 2022 Community not found at standard path.
pause
exit /b 1

:WDKMissing
echo [ERROR] WDK Kernel Mode libraries NOT FOUND at: "%KM_PATH%"
pause
exit /b 1
