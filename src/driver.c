#include <ntddk.h>

#include "include/hypervisor.h"
#include "include/shared_ioctl.h"

// Device Context
typedef struct _DEVICE_CONTEXT {
    ULONG Dummy;
} DEVICE_CONTEXT, *PDEVICE_CONTEXT;

// Global Hypervisor State
HYPERVISOR_STATE g_Hypervisor;

// Globals
PDEVICE_OBJECT g_DeviceObject = NULL;

// Forward declarations
void DriverUnload(PDRIVER_OBJECT DriverObject);
NTSTATUS DriverCreateClose(PDEVICE_OBJECT DeviceObject, PIRP Irp);
NTSTATUS DriverDispatch(PDEVICE_OBJECT DeviceObject, PIRP Irp);

// Driver Entry Point
NTSTATUS DriverEntry(PDRIVER_OBJECT DriverObject, PUNICODE_STRING RegistryPath) {
    NTSTATUS status = STATUS_SUCCESS;
    UNICODE_STRING deviceName;
    UNICODE_STRING symbolicLinkName;
    PDEVICE_OBJECT deviceObject = NULL;

    UNREFERENCED_PARAMETER(RegistryPath);

    DbgPrint("ContainerVM: Driver Entry Loaded\n");

    // 1. Create Device Object
    RtlInitUnicodeString(&deviceName, CVM_DEVICE_NAME);
    status = IoCreateDevice(
        DriverObject,
        0, // No extra device extension needed for raw WDM usually, but good practice to have some
        &deviceName,
        FILE_DEVICE_UNKNOWN,
        FILE_DEVICE_SECURE_OPEN,
        FALSE,
        &deviceObject
    );

    if (!NT_SUCCESS(status)) {
        DbgPrint("ContainerVM: IoCreateDevice failed (0x%X)\n", status);
        return status;
    }
    
    g_DeviceObject = deviceObject;

    // 2. Create Symbolic Link (for User Mode access)
    RtlInitUnicodeString(&symbolicLinkName, CVM_DOS_DEVICE_NAME);
    status = IoCreateSymbolicLink(&symbolicLinkName, &deviceName);
    
    if (!NT_SUCCESS(status)) {
        IoDeleteDevice(deviceObject);
        DbgPrint("ContainerVM: IoCreateSymbolicLink failed (0x%X)\n", status);
        return status;
    }

    // 3. Setup Dispatch Routines
    DriverObject->DriverUnload = DriverUnload;
    DriverObject->MajorFunction[IRP_MJ_CREATE] = DriverCreateClose;
    DriverObject->MajorFunction[IRP_MJ_CLOSE] = DriverCreateClose;
    DriverObject->MajorFunction[IRP_MJ_DEVICE_CONTROL] = DriverDispatch;

    // 4. Initialize Hypervisor
    status = HypervisorGlobalInit();
    if (!NT_SUCCESS(status)) {
        DbgPrint("ContainerVM: Failed to initialize hypervisor (0x%X)\n", status);
        IoDeleteSymbolicLink(&symbolicLinkName);
        IoDeleteDevice(deviceObject);
        return status;
    }

    DbgPrint("ContainerVM: Initialized Successfully. Waiting for IOCTLs...\n");
    return status;
}

void DriverUnload(PDRIVER_OBJECT DriverObject) {
    UNICODE_STRING symbolicLinkName;
    UNREFERENCED_PARAMETER(DriverObject);
    
    DbgPrint("ContainerVM: Driver Unload Called\n");
    
    // Stop Hypervisor
    HypervisorStop();
    
    // Delete Symbolic Link
    RtlInitUnicodeString(&symbolicLinkName, CVM_DOS_DEVICE_NAME);
    IoDeleteSymbolicLink(&symbolicLinkName);
    
    // Delete Device
    if (g_DeviceObject) {
        IoDeleteDevice(g_DeviceObject);
    }
    
    DbgPrint("ContainerVM: Driver Unloaded Successfully\n");
}

NTSTATUS DriverCreateClose(PDEVICE_OBJECT DeviceObject, PIRP Irp) {
    UNREFERENCED_PARAMETER(DeviceObject);
    
    Irp->IoStatus.Status = STATUS_SUCCESS;
    Irp->IoStatus.Information = 0;
    IoCompleteRequest(Irp, IO_NO_INCREMENT);
    return STATUS_SUCCESS;
}

NTSTATUS DriverDispatch(PDEVICE_OBJECT DeviceObject, PIRP Irp) {
    PIO_STACK_LOCATION stack = IoGetCurrentIrpStackLocation(Irp);
    NTSTATUS status = STATUS_SUCCESS;
    ULONG bytesInfo = 0;
    
    UNREFERENCED_PARAMETER(DeviceObject);

    switch (stack->Parameters.DeviceIoControl.IoControlCode) {
        case IOCTL_CVM_CREATE_CONTAINER: {
            DbgPrint("ContainerVM: IOCTL_CVM_CREATE_CONTAINER received\n");
            
            if (stack->Parameters.DeviceIoControl.InputBufferLength < sizeof(CVM_CREATE_PARAMS)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            
            PCVM_CREATE_PARAMS params = (PCVM_CREATE_PARAMS)Irp->AssociatedIrp.SystemBuffer;
            DbgPrint("  Request: Memory=%dMB, CPUs=%d\n", params->MemorySizeMB, params->CpuCount);
            
            // Logic to Create VCPU
            PVCPU_T vcpu = NULL;
            status = VcpuCreate(1001, params->MemorySizeMB, &vcpu); // Mock ID 1001
            
            if (NT_SUCCESS(status) && vcpu) {
                params->ContainerId = vcpu->VcpuId;
                bytesInfo = sizeof(CVM_CREATE_PARAMS);
                DbgPrint("  Success: Created VCPU ID %d\n", vcpu->VcpuId);
            }
            break;
        }

        case IOCTL_CVM_START_CONTAINER: {
            DbgPrint("ContainerVM: IOCTL_CVM_START_CONTAINER received\n");
            // Logic to Run VCPU
            // Find VCPU by ID (omitted loop for brevity, taking first)
            if (!IsListEmpty(&g_Hypervisor.VcpuListHead)) {
                PLIST_ENTRY entry = g_Hypervisor.VcpuListHead.Flink;
                PVCPU_T vcpu = CONTAINING_RECORD(entry, VCPU_T, ListEntry);
                
                // This blocks! In real world, use a system thread.
                status = VcpuRun(vcpu); 
            } else {
                status = STATUS_NOT_FOUND;
            }
            break;
        }

        case IOCTL_CVM_GET_STATS: {
             if (stack->Parameters.DeviceIoControl.OutputBufferLength < sizeof(CVM_STATS)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            
            PCVM_STATS stats = (PCVM_STATS)Irp->AssociatedIrp.SystemBuffer;
            RtlZeroMemory(stats, sizeof(CVM_STATS));
            
            // Collect global stats (mock)
            stats->TotalVmExits = 1234; 
            stats->ActiveContainers = 1;
            stats->TotalCycles = 500000;
            
            bytesInfo = sizeof(CVM_STATS);
            break;
        }

        case IOCTL_CVM_LOAD_IMAGE: {
            // Find VCPU (Mock: assumes container 1)
            // In real code, search list by Id
            if (IsListEmpty(&g_Hypervisor.VcpuListHead)) {
                status = STATUS_NOT_FOUND;
                break;
            }
            PLIST_ENTRY entry = g_Hypervisor.VcpuListHead.Flink;
            PVCPU_T vcpu = CONTAINING_RECORD(entry, VCPU_T, ListEntry);

            PCVM_LOAD_IMAGE_PARAMS params = (PCVM_LOAD_IMAGE_PARAMS)Irp->AssociatedIrp.SystemBuffer;
            
            if (stack->Parameters.DeviceIoControl.InputBufferLength < sizeof(CVM_LOAD_IMAGE_PARAMS) + params->ImageSize) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }

            // Safety Logic: Map Guest RAM to Host
            if (!vcpu->GuestRamBase) {
                status = STATUS_UNSUCCESSFUL;
                break;
            }
            
            // Bounds Check (2MB Boot Limit for prototype)
            if (params->LoadAddress + params->ImageSize > 2 * 1024 * 1024) {
                 DbgPrint("ContainerVM: Image too large for Boot Sector (limit 2MB)\n");
                 status = STATUS_INVALID_PARAMETER;
                 break;
            }
            
            // Dest: GuestRamBase + LoadAddress
            void* dest = (uint8_t*)vcpu->GuestRamBase + params->LoadAddress;
            
            // Source: Data follows the Params struct in the buffer
            void* imageData = (uint8_t*)params + sizeof(CVM_LOAD_IMAGE_PARAMS);
            
            // Safe Copy
            RtlCopyMemory(dest, imageData, params->ImageSize);
            
            DbgPrint("ContainerVM: Loaded %d bytes at OFFSET 0x%llx\n", params->ImageSize, params->LoadAddress);
            status = STATUS_SUCCESS;
            break;
        }
            
        default:
            status = STATUS_INVALID_DEVICE_REQUEST;
            break;
    }

    Irp->IoStatus.Status = status;
    Irp->IoStatus.Information = bytesInfo;
    IoCompleteRequest(Irp, IO_NO_INCREMENT);
    
    return status;
}
