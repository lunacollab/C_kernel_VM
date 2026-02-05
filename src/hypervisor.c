#include "include/hypervisor.h"

// Constants
#define POOL_TAG 'VMc'

extern HYPERVISOR_STATE g_Hypervisor;

// Helper to enable VMX on current processor
// Real implementation would require checking CPUID, CR4.VMXE, locking, etc.
static NTSTATUS EnableVmxOnCpu(PPER_CPU_DATA CpuData) {
    // 1. Check support (CPUID)
    // 2. Enable VMXE in CR4
    // 3. Alloc VMXON region
    // 4. Execute VMXON
    
    // Placeholder implementation
    CpuData->VmxonRegionVirt = ExAllocatePoolWithTag(NonPagedPool, 4096, POOL_TAG);
    if (!CpuData->VmxonRegionVirt) {
        return STATUS_INSUFFICIENT_RESOURCES;
    }
    RtlZeroMemory(CpuData->VmxonRegionVirt, 4096);
    
    // Virtual to Physical
    PHYSICAL_ADDRESS phys = MmGetPhysicalAddress(CpuData->VmxonRegionVirt);
    CpuData->VmxonRegionPhys = phys.QuadPart;
    
    // __vmx_on(&CpuData->VmxonRegionPhys); // Would need intrinsic
    
    return STATUS_SUCCESS;
}

static void DisableVmxOnCpu(PPER_CPU_DATA CpuData) {
    // __vmx_off(); // Would need intrinsic
    if (CpuData->VmxonRegionVirt) {
        ExFreePoolWithTag(CpuData->VmxonRegionVirt, POOL_TAG);
        CpuData->VmxonRegionVirt = NULL;
    }
}

NTSTATUS HypervisorGlobalInit() {
    // 1. Get Number of Processors
    g_Hypervisor.CpuCount = KeQueryActiveProcessorCount(NULL);
    
    // 2. Allocate Per-CPU Data
    g_Hypervisor.CpuData = ExAllocatePoolWithTag(NonPagedPool, 
        sizeof(PER_CPU_DATA) * g_Hypervisor.CpuCount, POOL_TAG);
        
    if (!g_Hypervisor.CpuData) {
        return STATUS_INSUFFICIENT_RESOURCES;
    }
    
    RtlZeroMemory(g_Hypervisor.CpuData, sizeof(PER_CPU_DATA) * g_Hypervisor.CpuCount);
    
    // 3. Initialize Lists/Locks
    InitializeListHead(&g_Hypervisor.VcpuListHead);
    KeInitializeSpinLock(&g_Hypervisor.VcpuListLock);
    
    // 4. Initialize VMX on all CPUs
    // Note: In real driver, use KeIpiGenericCall or similar to run on all CPUs
    // For this prototype, we just assume we would loop.
    NTSTATUS status = STATUS_SUCCESS;
    for (uint32_t i = 0; i < g_Hypervisor.CpuCount; i++) {
        // This is simplification. REAL CODE MUST RUN ON TARGET CPU.
        // For now, we just allocate the structures.
        status = EnableVmxOnCpu(&g_Hypervisor.CpuData[i]);
        if (!NT_SUCCESS(status)) break;
    }
    
    if (!NT_SUCCESS(status)) {
        HypervisorStop();
        return status;
    }
    
    return STATUS_SUCCESS;
}

void HypervisorStop() {
    // 1. Stop all VCPUs (not implemented yet)
    
    // 2. Disable VMX on all CPUs
    if (g_Hypervisor.CpuData) {
        for (uint32_t i = 0; i < g_Hypervisor.CpuCount; i++) {
             DisableVmxOnCpu(&g_Hypervisor.CpuData[i]);
        }
        ExFreePoolWithTag(g_Hypervisor.CpuData, POOL_TAG);
        g_Hypervisor.CpuData = NULL;
    }
}
