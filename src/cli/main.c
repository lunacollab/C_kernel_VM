#include <windows.h>
#include <stdio.h>
#include <winioctl.h>

// Helper to open the driver device
HANDLE CvmOpenDriver() {
    HANDLE hDevice = CreateFileW(
        L"\\\\.\\ContainerVM",
        GENERIC_READ | GENERIC_WRITE,
        0,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );

    if (hDevice == INVALID_HANDLE_VALUE) {
        printf("Error: Failed to open device (Error %lu)\n", GetLastError());
        return NULL;
    }
    return hDevice;
}

// IOCTL Codes (Mock)
#define IOCTL_CONTAINER_CREATE CTL_CODE(FILE_DEVICE_UNKNOWN, 0x800, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_CONTAINER_START  CTL_CODE(FILE_DEVICE_UNKNOWN, 0x801, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_CONTAINER_STOP   CTL_CODE(FILE_DEVICE_UNKNOWN, 0x802, METHOD_BUFFERED, FILE_ANY_ACCESS)

void CreateContainer(HANDLE hDevice) {
    DWORD bytesReturned;
    struct {
        int memoryMB;
        int cpuCount;
    } params = { 1024, 1 }; // 1GB Ram, 1 CPU

    if (DeviceIoControl(hDevice, IOCTL_CONTAINER_CREATE, &params, sizeof(params), NULL, 0, &bytesReturned, NULL)) {
        printf("Success: Container created.\n");
    } else {
        printf("Error: Container creation failed (Error %lu)\n", GetLastError());
    }
}

int main(int argc, char* argv[]) {
    printf("ContainerVM CLI Tool v1.0\n");
    printf("-------------------------\n");

    if (argc < 2) {
        printf("Usage: cvm.exe [command]\n");
        printf("Commands:\n");
        printf("  create   - Create a new container\n");
        printf("  start    - Start container\n");
        printf("  stop     - Stop container\n");
        return 1;
    }

    HANDLE hDevice = CvmOpenDriver();
    if (!hDevice) {
        printf("Driver not loaded or accessible. ensure ContainerVM.sys is running.\n");
        // For development/mock purposes, we don't exit hard if just testing build
        // return 1; 
    }

    if (strcmp(argv[1], "create") == 0) {
        if (hDevice) CreateContainer(hDevice);
        else printf("[Mock] Creating container (No driver connection)...\n");
    } 
    else if (strcmp(argv[1], "start") == 0) {
        printf("Starting container...\n");
    }
    else {
        printf("Unknown command: %s\n", argv[1]);
    }

    if (hDevice) CloseHandle(hDevice);
    return 0;
}
