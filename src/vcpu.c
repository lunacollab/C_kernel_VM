#include "include/hypervisor.h"

#include "include/vmcs.h"
#include "include/msr.h"
#include "include/vmx_ops.h"

#define POOL_TAG 'VMc'

extern HYPERVISOR_STATE g_Hypervisor;

// Forward declarations from vmcs_setup.c
NTSTATUS SetupVmcsControls(PVCPU_T Vcpu);
NTSTATUS SetupVmcsHostState(PVCPU_T Vcpu);
NTSTATUS SetupVmcsGuestState(PVCPU_T Vcpu);

// Forward declarations from ept.c
NTSTATUS EptInit(PVCPU_T Vcpu);

// Forward declarations from handlers.c
void HandleVmExit(PVCPU_T Vcpu);


NTSTATUS VcpuCreate(uint32_t ContainerId, uint32_t MemorySizeMB, PVCPU_T* OutVcpu) {
    PVCPU_T vcpu = NULL;
    
    // 1. Allocate VCPU structure
    vcpu = ExAllocatePoolWithTag(NonPagedPool, sizeof(VCPU_T), POOL_TAG);
    if (!vcpu) {
        return STATUS_INSUFFICIENT_RESOURCES;
    }
    RtlZeroMemory(vcpu, sizeof(VCPU_T));
    
    vcpu->ContainerId = ContainerId;
    vcpu->MemorySizeMB = MemorySizeMB;
    vcpu->State = VCPU_CREATED;
    
    // 2. Allocate VMCS Region (4KB aligned)
    vcpu->VmcsVirtual = ExAllocatePoolWithTag(NonPagedPool, 4096, POOL_TAG);
    if (!vcpu->VmcsVirtual) {
        ExFreePoolWithTag(vcpu, POOL_TAG);
        return STATUS_INSUFFICIENT_RESOURCES;
    }
    RtlZeroMemory(vcpu->VmcsVirtual, 4096);
    
    // Get Physical Address
    PHYSICAL_ADDRESS phys = MmGetPhysicalAddress(vcpu->VmcsVirtual);
    vcpu->VmcsPhysical = phys.QuadPart;
    
    // 2b. Allocate Host Stack (16KB)
    vcpu->HostStack = ExAllocatePoolWithTag(NonPagedPool, 0x4000, POOL_TAG);
    if (!vcpu->HostStack) {
         ExFreePoolWithTag(vcpu->VmcsVirtual, POOL_TAG);
         ExFreePoolWithTag(vcpu, POOL_TAG);
         return STATUS_INSUFFICIENT_RESOURCES;
    }
    // Calculate Top (Stack grows down)
    // We reserve 16 bytes at top for alignment and VCPU pointer
    vcpu->HostStackTop = (uint64_t)vcpu->HostStack + 0x4000 - 0x20;
    
    // Store Self-Pointer at the exact projected entry RSP
    // Assembly will do: mov rcx, [rsp] to get VCPU
    *(uint64_t*)(vcpu->HostStackTop) = (uint64_t)vcpu;
    
    // 3. Initialize VMCS Region
    // Read Basic VMX Information MSR for Revision ID
    uint64_t vmxBasic = ReadMsr(MSR_IA32_VMX_BASIC);
    uint32_t revisionId = (uint32_t)vmxBasic;
    
    // Write Revision ID to first 4 bytes of VMCS
    *(uint32_t*)vcpu->VmcsVirtual = revisionId;
    
    // 4. Setup VMCS
    // We must be on a CPU with VMX enabled? 
    // Usually VcpuCreate might execute on any core.
    // For VMPTRLD, we need to be on a core with VMXON.
    // We assume the thread is pinned or we do this in VcpuRun first time.
    // For this prototype, we'll try to do it here, assuming VMXON is global.
    
    VmxClear(&vcpu->VmcsPhysical);
    VmxPtrLd(&vcpu->VmcsPhysical);
    
    // Initialize EPT (Address Translation)
    if (!NT_SUCCESS(EptInit(vcpu))) {
        // Cleanup...
        return STATUS_UNSUCCESSFUL;
    }
    
    // Configure VMCS Fields (The heavy lifting)
    SetupVmcsControls(vcpu);
    SetupVmcsHostState(vcpu);
    SetupVmcsGuestState(vcpu);
    
    // 5. Add to Global List
    KLOCK_QUEUE_HANDLE lockHandle;
    KeAcquireInStackQueuedSpinLock(&g_Hypervisor.VcpuListLock, &lockHandle);
    InsertTailList(&g_Hypervisor.VcpuListHead, &vcpu->ListEntry);
    KeReleaseInStackQueuedSpinLock(&lockHandle);
    
    // Assign ID
    static uint32_t s_NextVcpuId = 1;
    vcpu->VcpuId = s_NextVcpuId++;
    
    *OutVcpu = vcpu;
    return STATUS_SUCCESS;
}


// Local HandleVmExit removed, using external from handlers.c

NTSTATUS VcpuRun(PVCPU_T Vcpu) {
    if (!Vcpu || Vcpu->State == VCPU_STOPPED) {
        return STATUS_INVALID_PARAMETER;
    }
    
    Vcpu->State = VCPU_RUNNING;
    
    // Enter Loop
    // In a real driver, this loop must be careful about IRQL and time slicing
    // because we are hijacking a host thread.
    
    // __vmx_vmptrld(&Vcpu->VmcsPhysical);
    
    // We use the Assembly Launcher which handles saving Host State
    // and context switching.
    // The Assembly loop will call HandleVmExit() on exits.
    
    // Check if Launched:
    // Implementation Detail: We need to know if we should VMLAUNCH (first time) or VMRESUME.
    // Ideally Vcpu->State tracks this.
    // For Prototype, let's assume we always re-launch or we need a 'Launched' flag.
    
    // SAFE CALL via Assembly Wrapper
    // AsmLaunchVm(HostStack, GuestState);
    AsmLaunchVm(NULL, Vcpu);
    
    // Note: AsmLaunchVm only returns if VMLAUNCH fails immediately, 
    // OR if the VM Exit Handler decided to "Stop VM" and return here.
    
    // Check for failure
    // (In real code we check RAX return value from assembly)
    
    return STATUS_SUCCESS;
}
