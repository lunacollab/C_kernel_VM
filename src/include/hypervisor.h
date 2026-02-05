#ifndef HYPERVISOR_H
#define HYPERVISOR_H

#include <ntddk.h>
#include "common_types.h"
#include "vmcs.h"

// VCPU State Enum
typedef enum _VCPU_STATE {
    VCPU_CREATED,
    VCPU_RUNNING,
    VCPU_EXITED,
    VCPU_PAUSED,
    VCPU_STOPPED
} VCPU_STATE;

// VCPU Context Structure
typedef struct _VCPU_T {
    uint32_t VcpuId;
    uint32_t ContainerId;
    uint32_t MemorySizeMB;

    // VMCS pointers
    uint64_t VmcsPhysical;
    PVOID VmcsVirtual;
    
    // EPT Pointer (EPTP)
    uint64_t EptPointer;
    PVOID GuestRamBase; // Virtual Address of start of Guest RAM (for Host access)
    
    // Host Logic
    uint8_t* HostStack;
    uint64_t HostStackTop;

    // State
    VCPU_STATE State;
    
    // Guest State
    GUEST_REGS Regs;
    SPECIAL_REGISTERS SpecialRegs;
    
    // Exit Info
    struct {
        uint32_t Reason;
        uint64_t Qualification;
        uint64_t GuestLinearAddr;
        uint64_t GuestPhysicalAddr;
    } LastExit;

    // Statistics
    uint64_t TotalExits;
    uint64_t TotalCycles;

    // List entry
    LIST_ENTRY ListEntry;
} VCPU_T, *PVCPU_T;

// Per-CPU Data Structure
typedef struct _PER_CPU_DATA {
    uint64_t VmxonRegionPhys;
    PVOID VmxonRegionVirt;
    
    PVCPU_T CurrentVcpu;
    
    uint64_t VmExits;
} PER_CPU_DATA, *PPER_CPU_DATA;

// Global Hypervisor State
typedef struct _HYPERVISOR_STATE {
    PPER_CPU_DATA CpuData;
    uint32_t CpuCount;
    
    LIST_ENTRY VcpuListHead;
    KSPIN_LOCK VcpuListLock;
    
} HYPERVISOR_STATE, *PHYPERVISOR_STATE;

// External Assembly Functions
extern void AsmLaunchVm(void* HostStack, void* GuestState);
extern void AsmVmExitEntryPoint(void);

// Functions
NTSTATUS HypervisorGlobalInit();
NTSTATUS HypervisorVcpuInit(PVCPU_T Vcpu);
void HypervisorStop();

NTSTATUS VcpuCreate(uint32_t ContainerId, uint32_t MemorySizeMB, PVCPU_T* OutVcpu);
NTSTATUS VcpuRun(PVCPU_T Vcpu);

#endif // HYPERVISOR_H
