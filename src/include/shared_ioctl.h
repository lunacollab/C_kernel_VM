#ifndef SHARED_IOCTL_H
#define SHARED_IOCTL_H

// IOCTL Codes shared between Kernel and User Mode

#define CVM_DEVICE_NAME     L"\\Device\\ContainerVM"
#define CVM_DOS_DEVICE_NAME L"\\DosDevices\\ContainerVM"
#define CVM_USER_DEVICE     L"\\\\.\\ContainerVM"

#define CVM_IOCTL_TYPE 0x8000

#define IOCTL_CVM_CREATE_CONTAINER \
    CTL_CODE(CVM_IOCTL_TYPE, 0x800, METHOD_BUFFERED, FILE_ANY_ACCESS)

#define IOCTL_CVM_START_CONTAINER \
    CTL_CODE(CVM_IOCTL_TYPE, 0x801, METHOD_BUFFERED, FILE_ANY_ACCESS)

#define IOCTL_CVM_STOP_CONTAINER \
    CTL_CODE(CVM_IOCTL_TYPE, 0x802, METHOD_BUFFERED, FILE_ANY_ACCESS)

#define IOCTL_CVM_GET_STATS \
    CTL_CODE(CVM_IOCTL_TYPE, 0x803, METHOD_BUFFERED, FILE_ANY_ACCESS)

#define IOCTL_CVM_LOAD_IMAGE \
    CTL_CODE(CVM_IOCTL_TYPE, 0x804, METHOD_BUFFERED, FILE_ANY_ACCESS)

// Data Structures used for communication

typedef struct _CVM_CREATE_PARAMS {
    uint32_t MemorySizeMB;
    uint32_t CpuCount;
    uint32_t ContainerId; // Output
} CVM_CREATE_PARAMS, *PCVM_CREATE_PARAMS;

typedef struct _CVM_STATS {
    uint64_t TotalVmExits;
    uint64_t ActiveContainers;
    uint64_t TotalCycles;
} CVM_STATS, *PCVM_STATS;

typedef struct _CVM_LOAD_IMAGE_PARAMS {
    uint32_t ContainerId;
    uint32_t ImageSize;
    uint64_t LoadAddress;
    // Data follows immediately after struct in buffer
} CVM_LOAD_IMAGE_PARAMS, *PCVM_LOAD_IMAGE_PARAMS;

#endif // SHARED_IOCTL_H
