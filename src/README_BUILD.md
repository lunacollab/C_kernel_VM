# Building ContainerVM Kernel Driver

This project is a Windows Kernel Mode Driver (KMDF/WDM) implementing a lightweight Container VM Hypervisor.

## Prerequisites

1.  **Visual Studio 2019/2022** with "Desktop development with C++" workload.
2.  **Windows Driver Kit (WDK)** compatible with your SDK version.

## Project Structure

*   `driver.c` - Driver Entry/Unload
*   `hypervisor.c` - Global Hypervisor Initialization
*   `vcpu.c` - VCPU Lifecycle & Run Loop
*   `vmcs_setup.c` - VMCS Configuration
*   `ept.c` - Extended Page Tables (Memory Virtualization)
*   `handlers.c` - VM Exit Handlers (CPUID, I/O)
*   `include/` - Header files

## Compilation Instructions

1.  Open Visual Studio.
2.  Create a new project: **Kernel Mode Driver, Empty (KMDF)**.
3.  Add all `.c` files from `src/` to **Source Files**.
4.  Add all `.h` files from `src/include/` to **Header Files**.
5.  Project Properties:
    *   **C/C++ -> General -> Additional Include Directories**: Add `$(ProjectDir)src`.
    *   **Driver Settings**: Set Target OS Version (e.g., Windows 10/11).
    *   **C/C++ -> Optimization**: Disable optimization (`/Od`) for debugging.
6.  Build Solution (`Ctrl+Shift+B`).

## Running / Testing

1.  Enable Test Signing on your test machine:
    ```cmd
    bcdedit /set testsigning on
    shutdown /r /t 0
    ```
2.  Install the driver:
    ```cmd
    sc create ContainerVM type= kernel binPath= C:\Path\To\ContainerVM.sys
    sc start ContainerVM
    ```
3.  Monitor output using **DebugView** (Sysinternals) or Windbg.

## Notes

*   This is a **Phase 1 Prototype**. It initializes VMX, sets up a VCPU with EPT, and handles basic exits.
*   It performs a "Blue Pill" style launch (Host -> Guest) but does not yet load a full OS payload. The guest RIP is set to `0x80000000`.
*   Real-world usage requires implementing `vmx_vmlaunch` in Assembly (MASM) to properly handle register context switching, which cannot be done purely in C.
