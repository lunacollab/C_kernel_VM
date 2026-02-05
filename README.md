# ContainerVM

A lightweight Type-2 Hypervisor for Windows, built using the Windows Driver Kit (WDK) and Intel VT-x. This project demonstrates the implementation of a VMX-based hypervisor capable of running raw binary payloads in a contained environment.

## Disclaimer

**Warning: Kernel Mode Software**

This project includes a Kernel Mode Driver (`.sys`) that interacts directly with hardware virtualization features. Errors at this level will cause immediate system crashes (BSOD).

*   **Do not run this software on production machines.**
*   **Recommended:** Use a Virtual Machine (VirtualBox, VMware with Nested Virtualization) or a dedicated test computer.

## Prerequisites

*   Windows 10 or 11 (x64).
*   Visual Studio 2022 with C++ Desktop Development support.
*   Windows Driver Kit (WDK).
*   Intel Processor with VT-x virtualization support enabled in BIOS.

## Build Instructions

### 1. User Mode Tools
Builds the Dashboard (`cvm_dashboard.exe`) and CLI tools.

```cmd
cmake -S . -B build_msvc
cmake --build build_msvc --config Release
```

### 2. Kernel Driver
Builds the `ContainerVM.sys` driver using the WDK environment.

```cmd
build_driver.bat
```

## Usage

### Simulation Mode (Safe)
Allows testing the Dashboard interface without loading the kernel driver.

1.  Run `run_dashboard_only.bat`.
2.  Select **Y** when asked to enable Simulation Mode.

### Hypervisor Mode (Kernel)
Requires Administrator privileges and Test Signing enabled (or "Disable Driver Signature Enforcement" on boot).

1.  **Preparation**: Enable test signing if standard loading fails.
    ```cmd
    bcdedit /set testsigning on
    ```
    (Restart required)

2.  **Launch**:
    Run the automated script to register the service and start the dashboard.
    ```cmd
    run_demo.bat
    ```

3.  **Controls**:
    *   [1] Connect to Driver.
    *   [5] Load Payload (Select `tests/test_payload.bin`).
    *   [3] Start VM.

## License

MIT License. See `LICENSE` file for details.

## Project Links

*   **Repository**: https://github.com/lunacollab/C_kernel_VM
*   **Issues**: https://github.com/lunacollab/C_kernel_VM/issues
*   **Contributors**: https://github.com/lunacollab/C_kernel_VM/graphs/contributors
