#include <windows.h>
#include <stdio.h>
#include <conio.h>
#include <stdint.h>
#include <time.h>
#include "../include/shared_ioctl.h"

// Console Color Helpers
void SetColor(int color) {
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    SetConsoleTextAttribute(hConsole, color);
}

void ClearScreen() {
    system("cls");
}

void DrawBox(int x, int y, int width, int height, const char* title) {
    (void)x; (void)y; (void)width; (void)height; (void)title;
    // Basic ASCII Box Drawing
    // Not implementing full cursor positioning to keep main.c simple without ncurses
    // Just conceptual printing
}

// (Removed Duplicate CvmOpenDriver)

// Global State
HANDLE hDriver = INVALID_HANDLE_VALUE;
CVM_STATS latestStats = {0};
uint32_t activeContainerId = 0;
int g_IsMockMode = 0; // 0=Real, 1=Simulation

// IOCTL Wrapper
HANDLE CvmOpenDriver() {
    HANDLE hDevice = CreateFileW(
        CVM_USER_DEVICE,
        GENERIC_READ | GENERIC_WRITE,
        0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL
    );

    if (hDevice == INVALID_HANDLE_VALUE) {
        DWORD err = GetLastError();
        SetColor(12); // Red
        printf("\n   [!] Failed to open Driver (Error %lu)\n", err);
        if (err == 2) { // File Not Found
            printf("   [i] ContainerVM.sys is not loaded.\n");
            printf("   [?] Enable SIMULATION MODE? (Everything will be faked) [Y/n]: ");
            SetColor(7);
            char ans = 'y';
            ans = _getch();
            if (ans == 'y' || ans == 'Y' || ans == 13) { // Enter or Y
                g_IsMockMode = 1;
                SetColor(10);
                printf("\n   [+] SIMULATION MODE ENABLED.\n");
                Sleep(1000);
                return (HANDLE)0xDEADBEEF; // Fake Handle
            }
        }
        SetColor(7);
        return NULL;
    }
    g_IsMockMode = 0;
    return hDevice;
}

void RenderDashboard() {
    ClearScreen();
    SetColor(11); // Cyan
    printf("================================================================================\n");
    printf("   CONTAINER VM - HYPERVISOR CONTROL PANEL                                      \n");
    printf("================================================================================\n");
    SetColor(7); // White

    printf("\n");
    printf("   [ STATUS ]\n");
    if (hDriver != INVALID_HANDLE_VALUE) {
        if (g_IsMockMode) {
             SetColor(13); // Magenta
             printf("   DRIVER: ** SIMULATION / MOCK MODE **\n");
        } else {
             SetColor(10); // Green
             printf("   DRIVER: CONNECTED (ContainerVM.sys loaded)\n");
        }
    } else {
        SetColor(12); // Red
        printf("   DRIVER: DISCONNECTED (Is the driver loaded?)\n");
    }
    SetColor(7);

    printf("\n");
    printf("   [ STATISTICS ]\n");
    printf("   Active Containers: %llu\n", latestStats.ActiveContainers);
    printf("   Total VM Exits   : %llu\n", latestStats.TotalVmExits);
    printf("   CPU Cycles Est.  : %llu\n", latestStats.TotalCycles);

    printf("\n");
    printf("   [ CONTROLS ]\n");
    printf("   [1] Attach/Connect Driver\n");
    printf("   [2] Create Container Instance\n");
    printf("   [3] Start Container (Run VCPU)\n");
    printf("   [4] Stop Container\n");
    printf("   [5] Load File (ISO/BIN)\n");
    printf("   [R] Refresh Stats\n");
    printf("   [Q] Quit\n");

    printf("\n");
    printf("   [ LOGS ]\n");
    // Placeholder for log buffer
    printf("   > System initialized.\n");
    if (activeContainerId > 0) {
        printf("   > Container #%d created successfully.\n", activeContainerId);
    }
    
    printf("\n");
    SetColor(14); // Yellow
    printf("   COMMAND > ");
}

int main() {
    char ch;
    int running = 1;

    // Set Window Title
    SetConsoleTitleW(L"Container VM Dashboard");

    while (running) {
        RenderDashboard();
        
        ch = _getch();
        
        switch (ch) {
            case '1': // Attach
                if (hDriver != INVALID_HANDLE_VALUE) CloseHandle(hDriver);
                hDriver = CvmOpenDriver();
                if (hDriver != INVALID_HANDLE_VALUE) {
                    // Pull initial stats
                    DWORD bytes = 0;
                    DeviceIoControl(hDriver, IOCTL_CVM_GET_STATS, NULL, 0, &latestStats, sizeof(latestStats), &bytes, NULL);
                }
                break;
                
            case '2': // Create
                if (hDriver != INVALID_HANDLE_VALUE) {
                    int ramInput = 0;
                    SetColor(14); // Yellow
                    printf("\n   [?] Enter Memory Size (MB): ");
                    SetColor(7);
                    scanf("%d", &ramInput);
                    
                    if (ramInput <= 0) ramInput = 1024; // Default
                    
                    BOOL success = FALSE;
                    if (g_IsMockMode) {
                        Sleep(500); // Simulate delay
                        activeContainerId = 1001; 
                        latestStats.ActiveContainers++;
                        success = TRUE;
                    } else {
                        CVM_CREATE_PARAMS params = { (uint32_t)ramInput, 1, 0 };
                        DWORD bytes = 0;
                        if (DeviceIoControl(hDriver, IOCTL_CVM_CREATE_CONTAINER, &params, sizeof(params), NULL, 0, &bytes, NULL)) {
                            activeContainerId = params.ContainerId;
                            latestStats.ActiveContainers++;
                            success = TRUE;
                        }
                    }

                    if (success) {
                        printf("   [+] Container Created with %d MB RAM.\n", ramInput);
                    } else {
                        printf("   [-] Failed to create container.\n");
                    }
                    // Clear buffer
                    while ((ch = getchar()) != '\n' && ch != EOF); 
                }
                break;
                
            case '3': // Start
                if (hDriver != INVALID_HANDLE_VALUE) {
                    printf("\n   [!] Starting VM... (Press Key to force break if stuck)\n");
                    if (g_IsMockMode) {
                        printf("   [SIM] Executing VMLAUNCH...\n");
                        Sleep(800);
                        printf("   [SIM] VM Exited (Reason: HLT or IO)\n");
                        latestStats.TotalVmExits += 105;
                        latestStats.TotalCycles += 5000;
                    } else {
                        DeviceIoControl(hDriver, IOCTL_CVM_START_CONTAINER, NULL, 0, NULL, 0, NULL, NULL);
                    }
                }
                break;

            case '5': // Load File
                if (hDriver != INVALID_HANDLE_VALUE) {
                    char filepath[256];
                    SetColor(14);
                    printf("\n   [?] Enter Path to ISO/BIN: ");
                    SetColor(7);
                    scanf("%255s", filepath);
                    
                    FILE* f = fopen(filepath, "rb");
                    if (!f) {
                        printf("   [-] File not found: %s\n", filepath);
                    } else {
                        // Get size
                        fseek(f, 0, SEEK_END);
                        long size = ftell(f);
                        fseek(f, 0, SEEK_SET);
                        
                        if (size > 2 * 1024 * 1024) { // 2MB Limit check
                             printf("   [!] File too large (>2MB) for prototype boot sector.\n");
                             printf("       Loading first 2MB only...\n");
                             size = 2 * 1024 * 1024;
                        }
                        
                        // Buffer = Params + Data
                        size_t totalBufferSize = sizeof(CVM_LOAD_IMAGE_PARAMS) + size;
                        uint8_t* buffer = (uint8_t*)malloc(totalBufferSize);
                        if (buffer) {
                            PCVM_LOAD_IMAGE_PARAMS params = (PCVM_LOAD_IMAGE_PARAMS)buffer;
                            params->ContainerId = activeContainerId;
                            params->ImageSize = (uint32_t)size;
                            params->LoadAddress = 0x0000; // Load at beginning of RAM
                            // Note: VCPU RIP must match this.
                            // Let's stick to 0x7C00 linear for boot emulation
                            
                            // Read file into buffer after params
                            fread(buffer + sizeof(CVM_LOAD_IMAGE_PARAMS), 1, size, f);
                            
                            DWORD bytes = 0;
                            if (DeviceIoControl(hDriver, IOCTL_CVM_LOAD_IMAGE, buffer, totalBufferSize, NULL, 0, &bytes, NULL)) {
                                printf("   [+] Loaded %ld bytes to Guest RAM.\n", size);
                            } else {
                                printf("   [-] Driver Rejected Load (Error %lu)\n", GetLastError());
                            }
                            free(buffer);
                        }
                        fclose(f);
                    }
                    while ((ch = getchar()) != '\n' && ch != EOF);
                }
                break;
            case 'R': // Refresh
                if (hDriver != INVALID_HANDLE_VALUE) {
                    DWORD bytes = 0;
                    DeviceIoControl(hDriver, IOCTL_CVM_GET_STATS, NULL, 0, &latestStats, sizeof(latestStats), &bytes, NULL);
                }
                break;

            case 'q':
            case 'Q': // Quit
                running = 0;
                break;
        }
    }

    if (hDriver != INVALID_HANDLE_VALUE) CloseHandle(hDriver);
    return 0;
}
