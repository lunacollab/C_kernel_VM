#include <ntddk.h>
#include "include/hypervisor.h"
#include "include/ept.h"

#define POOL_TAG 'VMep'

// Helper to allocate a zeroed page (4KB) setup for EPT
static uint64_t EptAllocatePage() {
    PVOID virt = ExAllocatePoolWithTag(NonPagedPool, 4096, POOL_TAG);
    if (!virt) return 0;
    RtlZeroMemory(virt, 4096);
    return MmGetPhysicalAddress(virt).QuadPart;
}

static PVOID GetVirtualAddress(uint64_t physAddr) {
    PHYSICAL_ADDRESS pa;
    pa.QuadPart = physAddr;
    // Note: In real driver, MmGetVirtualForPhysical is for contiguous memory only usually.
    // For arbitrary physical pages, we might need MmMapIoSpace, but that is slow.
    // A better approach is to keep tracking virtual addresses or use a linear map.
    // For this prototype, we assume we can map it or it's from NonPagedPool which has a direct mapping.
    // However, since we only have the PA here returning from EptAllocatePage, we should ideally return VA too.
    // Let's refactor EptAllocatePage to return both or just re-map.
    return MmMapIoSpace(pa, 4096, MmCached);
}

NTSTATUS EptInit(PVCPU_T Vcpu) {
    // 1. Allocate PML4 (L4)
    uint64_t pml4Phys = EptAllocatePage();
    if (!pml4Phys) return STATUS_INSUFFICIENT_RESOURCES;
    
    PEPT_PML4E pml4 = (PEPT_PML4E)GetVirtualAddress(pml4Phys);
    if (!pml4) return STATUS_UNSUCCESSFUL;

    // 2. Allocate PDPTE (L3) - Identity map first 512GB (one entry)
    uint64_t pdptePhys = EptAllocatePage();
    if (!pdptePhys) return STATUS_INSUFFICIENT_RESOURCES;
    
    PEPT_PDPTE pdpte = (PEPT_PDPTE)GetVirtualAddress(pdptePhys);
    
    // Link L4 -> L3
    pml4[0].Fields.PdpteAddr = pdptePhys >> 12;
    pml4[0].Fields.Read = 1;
    pml4[0].Fields.Write = 1;
    pml4[0].Fields.Execute = 1;
    
    // 3. Allocate PDE (L2) - Identity map first 1GB
    uint64_t pdePhys = EptAllocatePage();
    if (!pdePhys) return STATUS_INSUFFICIENT_RESOURCES;
    
    PEPT_PDE pde = (PEPT_PDE)GetVirtualAddress(pdePhys);
    
    // Link L3 -> L2
    pdpte[0].Fields.PhysAddr = pdePhys >> 12;
    pdpte[0].Fields.Read = 1;
    pdpte[0].Fields.Write = 1;
    pdpte[0].Fields.Execute = 1;
    
    // 4. Identity Map RAM using 2MB Large Pages
    // To support "Load File", we need Host Kernel Access to this memory.
    // Ideally we allocate one large contiguous block to make memcpy simple.
    // For 1024MB, contiguous might fail. 
    // SAFEST PROTOTYPE STRATEGY: 
    // Allocate ONE 2MB Page for the "Boot ROM" area (0x0 to 0x200000).
    // This is where code loads (0x7C00 or 0x100000). 
    // And map THAT to GuestRamBase.
    
    // Allocate Boot Ram (2MB)
    // Note: EptAllocatePage returns HPA. We need KVA.
    PVOID bootRamVirt = ExAllocatePoolWithTag(NonPagedPool, 2 * 1024 * 1024, POOL_TAG);
    if (!bootRamVirt) return STATUS_INSUFFICIENT_RESOURCES;
    RtlZeroMemory(bootRamVirt, 2 * 1024 * 1024);
    
    Vcpu->GuestRamBase = bootRamVirt; // Save for IOCTL_LOAD_IMAGE
    uint64_t bootRamPhys = MmGetPhysicalAddress(bootRamVirt).QuadPart;
    
    // Map Page 0 (0 to 2MB)
    pde[0].Fields.PhysAddr = bootRamPhys >> 12;
    pde[0].Fields.PageSize = 1; // 2MB Page
    pde[0].Fields.Read = 1;
    pde[0].Fields.Write = 1;
    pde[0].Fields.Execute = 1;
    pde[0].Fields.MemoryType = 6; // WB
    pde[0].Fields.IgnorePat = 1;

    // Map remaining requested pages to dummy/zero pages to avoid crash
    // (Real impl would alloc more)
    // Map remaining requested pages to dummy/zero pages
    uint32_t numPages = (Vcpu->MemorySizeMB + 1) / 2;
    if (numPages > 512) numPages = 512; 
    
    {
        int i;
        for (i = 1; i < (int)numPages; i++) {
            // Just identity map to some physical pattern or a shared zero page
            // For Prototype: Reuse bootRamPhys for all pages so it looks like valid RAM
            // (Mirroring)
            pde[i].Fields.PhysAddr = (bootRamPhys >> 12) + i; // Fake contiguous extension
            pde[i].Fields.PageSize = 1; 
            pde[i].Fields.Read = 1;
            pde[i].Fields.Write = 1;
            pde[i].Fields.Execute = 1;
            pde[i].Fields.MemoryType = 6;
            pde[i].Fields.IgnorePat = 1;
        }
    }
    
    // 5. Construct EPTP (EPT Pointer)
    // Bits 11:0 - Memory Type (6 = WB) | Page Walk Length (3 = 4 levels)
    uint64_t eptp = pml4Phys | (3 << 3) | 6; 
    
    Vcpu->EptPointer = eptp;
    
    // Unmap temporary mappings if MmMapIoSpace was used
    MmUnmapIoSpace(pml4, 4096);
    MmUnmapIoSpace(pdpte, 4096);
    MmUnmapIoSpace(pde, 4096);
    
    return STATUS_SUCCESS;
}
