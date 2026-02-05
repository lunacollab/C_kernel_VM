# How to RUN this Container VM (Safe Mode)

## 📌 Safety Notice (Read First!)
You are about to run a **Ring 0 Kernel Driver**. Writing bad code here can cause a **Blue Screen of Death (BSOD)**.
*   **The Code provided is a PROTOTYPE.** It contains safeguards (e.g., loop limits in `VcpuRun` to prevent freezing).
*   **It does NOT run a full Windows/Linux OS yet.** It runs a "Hello World" style guest environment.
*   **Recommendation:** Run this inside a **Virtual Machine** (e.g., VMWare Workstation with "Virtualize Intel VT-x/EPT" enabled) to prevent crashing your main PC.

---

## 🚀 Step 1: Build the Driver
1.  Open `ContainerVM.sln` (created via VS) or use the source files.
2.  Select **x64** and **Debug**.
3.  Build Solution -> Output: `ContainerVM.sys`.

## 🚀 Step 2: Build the TUI Tool
1.  Open the CLI/TUI project (CMake or VS).
2.  Build `cvm_dashboard.exe`.

## 🚀 Step 3: Load the Kernel Driver
Open `cmd.exe` as **Administrator**:

1.  **Enable Test Signing (First time only, requires Reboot)**:
    ```cmd
    bcdedit /set testsigning on
    shutdown /r /t 0
    ```

2.  **Create and Start Service**:
    ```cmd
    sc create ContainerVM type= kernel binPath= "C:\Path\To\your\ContainerVM.sys"
    sc start ContainerVM
    ```
    *If successful, it will say `STATE : 4 RUNNING`.*

## 🚀 Step 4: Run the Dashboard
1.  Run `cvm_dashboard.exe`.
2.  **Option [1]**: Connect to Driver. It should say "CONNECTED".
3.  **Option [2]**: Create Container.
    *   **Enter RAM**: Type `512` (for 512MB) or `1024` (for 1GB).
    *   The Driver allocates this memory using EPT.
4.  **Option [3]**: Start Container.
    *   The TUI sends IOCTL to Driver.
    *   Driver executes `VMLAUNCH`.
    *   Since this is a prototype, the VCPU runs for a short burst (100 exits) and returns, to ensure your machine doesn't freeze.
5.  **Option [4]**: Stop/Unload.

## ❓ How It Works (Under the Hood)
1.  **Memory**: When you type `512MB`, the driver calculates `512 / 2 = 256` pages (2MB each). It updates the **EPT (Extended Page Tables)** to map these Guest Physical Addresses to real RAM.
2.  **Execution**: The CPU switches to **Guest Mode (Non-Root)**. It executes instructions at `0x80000000`.
3.  **Exit**: When the Guest tries to print to screen (IO Port `0x3F8`), the CPU pauses the VM, switches back to Host (Driver), prints the character to DebugView, and resumes the VM.

## ⚠️ Troubleshooting
*   **"System error 1275"**: Driver blocked by Windows. Disable Secure Boot or enable Test Signing.
*   **BSOD**: If this happens, your computer will restart. The driver is not auto-start, so it won't crash on boot loops. Just fix code and try again.
