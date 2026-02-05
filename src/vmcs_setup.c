#include "include/hypervisor.h"
#include "include/vmcs.h"
#include "include/msr.h"
#include "include/vmx_ops.h"

// Segment Access Rights
#define SEGMENT_AR_TYPE_MASK            0x0F
#define SEGMENT_AR_S                    0x10
#define SEGMENT_AR_DPL_SHIFT            5
#define SEGMENT_AR_P                    0x80
#define SEGMENT_AR_L                    0x2000
#define SEGMENT_AR_DB                   0x4000
#define SEGMENT_AR_G                    0x8000
#define SEGMENT_UNUSABLE                0x10000

NTSTATUS SetupVmcsControls(PVCPU_T Vcpu) {
    uint64_t msrVal;
    uint32_t ctrl;

    // 1. PIN-BASED CONTROLS
    // Read capability MSR
    msrVal = ReadMsr(MSR_IA32_VMX_PINBASED_CTLS);
    
    // Default settings: External Interrupt Exiting, NMI Exiting
    ctrl = 0;
    // ctrl |= (1 << 0); // External Interrupt Exiting
    // ctrl |= (1 << 3); // NMI Exiting
    
    ctrl = AdjustControl(ctrl, msrVal);
    VmxWrite(VMCS_CTRL_PIN_BASED, ctrl);

    // 2. PRIMARY PROCESSOR-BASED CONTROLS
    msrVal = ReadMsr(MSR_IA32_VMX_PROCBASED_CTLS);
    ctrl = 0;
    
    // Enable Secondary Controls
    ctrl |= (1 << 31); // Activate Secondary Controls
    // Enable MSR Bitmaps (intercept specific MSRs)
    ctrl |= (1 << 28); 
    
    ctrl = AdjustControl(ctrl, msrVal);
    VmxWrite(VMCS_CTRL_PROCESSOR_BASED, ctrl);

    // 3. SECONDARY PROCESSOR-BASED CONTROLS
    msrVal = ReadMsr(MSR_IA32_VMX_PROCBASED_CTLS2);
    ctrl = 0;
    
    // Enable EPT (Extended Page Tables)
    ctrl |= (1 << 1); 
    // Enable RDTSCP
    ctrl |= (1 << 3);
    // Unrestricted Guest (Real mode support)
    ctrl |= (1 << 7);
    
    ctrl = AdjustControl(ctrl, msrVal);
    VmxWrite(VMCS_CTRL_SECONDARY_PROCESSOR_BASED, ctrl);

    // 4. VM-EXIT CONTROLS
    msrVal = ReadMsr(MSR_IA32_VMX_EXIT_CTLS);
    ctrl = 0;
    ctrl |= (1 << 9);  // Host Address Space Size (64-bit host)
    ctrl |= (1 << 15); // Acknowledge interrupt on exit
    
    ctrl = AdjustControl(ctrl, msrVal);
    VmxWrite(VMCS_CTRL_VM_EXIT_CONTROLS, ctrl);

    // 5. VM-ENTRY CONTROLS
    msrVal = ReadMsr(MSR_IA32_VMX_ENTRY_CTLS);
    ctrl = 0;
    ctrl |= (1 << 9);  // IA-32e Mode Guest (64-bit guest)
    
    ctrl = AdjustControl(ctrl, msrVal);
    VmxWrite(VMCS_CTRL_VM_ENTRY_CONTROLS, ctrl);

    // 6. SETUP EPT
    VmxWrite(VMCS_CTRL_EPT_POINTER, Vcpu->EptPointer); 

    return STATUS_SUCCESS;
}

NTSTATUS SetupVmcsHostState(PVCPU_T Vcpu) {
    // Host State should match the current driver execution state
    // We need to capture current Segment Selectors, CR3, etc.
    // Note: In real driver, GetSegmentSelector is an assembly function
    // For now we use placeholders or assume standard kernel values

    // CR0, CR3, CR4
    VmxWrite(VMCS_HOST_CR0, ReadMsr(MSR_IA32_VMX_CR0_FIXED0) | __readcr0());
    VmxWrite(VMCS_HOST_CR3, __readcr3());
    VmxWrite(VMCS_HOST_CR4, ReadMsr(MSR_IA32_VMX_CR4_FIXED0) | __readcr4());

    // Segments
    // Kernel code selector is usually 0x10, Data 0x18 in Windows x64
    // But we should read them dynamically
    // VmxWrite(VMCS_HOST_CS_SELECTOR, __readcs()); // intrinsic needed
    // VmxWrite(VMCS_HOST_DS_SELECTOR, __readds());
    // ...
    // Using standard Windows assumptions for prototype:
    VmxWrite(VMCS_HOST_CS_SELECTOR, 0x10); 
    VmxWrite(VMCS_HOST_SS_SELECTOR, 0x18);
    VmxWrite(VMCS_HOST_DS_SELECTOR, 0x2B); // User data often used for FS/GS
    VmxWrite(VMCS_HOST_ES_SELECTOR, 0x2B);
    VmxWrite(VMCS_HOST_FS_SELECTOR, 0x53); // Special kernel FS
    VmxWrite(VMCS_HOST_GS_SELECTOR, 0x2B);
    VmxWrite(VMCS_HOST_TR_SELECTOR, 0x40);

    // MSRs
    VmxWrite(VMCS_HOST_FS_BASE, ReadMsr(MSR_IA32_FS_BASE));
    VmxWrite(VMCS_HOST_GS_BASE, ReadMsr(MSR_IA32_GS_BASE));
    
    // Stack Pointer & Instruction Pointer
    // For Host RSP, we typically use the kernel stack current at VMLAUNCH.
    // However, to be safe, we should allocate a dedicated stack for the hypervisor 
    // or rely on the driver not changing stack significantly.
    // For Prototype: Use current RSP (will be captured in AsmLaunchVm wrapper ideally).
    // Or set it to a known top of a pre-allocated stack in VCPU structure.
    
    // VmxWrite(VMCS_HOST_RSP, (uint64_t)Vcpu->HostStackLimit); // Defined in VCPU ideally
    
    // VMX HOST RSP
    // We point to the stack we prepared in VcpuCreate
    // It contains the VCPU pointer at [RSP].
    VmxWrite(VMCS_HOST_RSP, Vcpu->HostStackTop);
    
    // IMPORTANT: Host RIP must point to our Assembly Entry Handler
    VmxWrite(VMCS_HOST_RIP, (uint64_t)AsmVmExitEntryPoint);

    return STATUS_SUCCESS;
}

NTSTATUS SetupVmcsGuestState(PVCPU_T Vcpu) {
    // Setup generic "Reset" state for the Guest
    
    // 1. CR Registers
    // Must honor Fixed0/Fixed1 requirements
    uint64_t cr0 = 0x20 | 0x1; // PE, NE
    cr0 = AdjustControl((uint32_t)cr0, ReadMsr(MSR_IA32_VMX_CR0_FIXED0)); // Fix invalid bits from bottom
    // Note: Fixed1 check needed usually too
    
    uint64_t cr4 = 0x2000; // PAE
    
    VmxWrite(VMCS_GUEST_CR0, cr0);
    VmxWrite(VMCS_GUEST_CR3, 0); // Guest CR3 (page table) - to be set later
    VmxWrite(VMCS_GUEST_CR4, cr4);
    
    // 2. Segment Selectors
    // Flat 64-bit model
    VmxWrite(VMCS_GUEST_CS_SELECTOR, 0x10);
    VmxWrite(VMCS_GUEST_CS_LIMIT, 0xFFFFFFFF);
    VmxWrite(VMCS_GUEST_CS_AR_BYTES, 0xA09B); // L=1 (64bit), Present, Code, Readable

    VmxWrite(VMCS_GUEST_SS_SELECTOR, 0x18);
    VmxWrite(VMCS_GUEST_SS_LIMIT, 0xFFFFFFFF);
    VmxWrite(VMCS_GUEST_SS_AR_BYTES, 0xC093); // Present, Data, Writable

    // TR (Task Register) - Valid TR is required for VMLAUNCH
    VmxWrite(VMCS_GUEST_TR_SELECTOR, 0x40);
    VmxWrite(VMCS_GUEST_TR_LIMIT, 0x67);
    VmxWrite(VMCS_GUEST_TR_AR_BYTES, 0x8B); // Busy TSS
    VmxWrite(VMCS_GUEST_TR_BASE, 0);

    // GDTR/IDTR
    VmxWrite(VMCS_GUEST_GDTR_BASE, 0);
    VmxWrite(VMCS_GUEST_GDTR_LIMIT, 0xFFFF);
    VmxWrite(VMCS_GUEST_IDTR_BASE, 0);
    VmxWrite(VMCS_GUEST_IDTR_LIMIT, 0xFFFF);

    // 3. Registers
    VmxWrite(VMCS_GUEST_RFLAGS, 0x2); // Recommended 0x2
    VmxWrite(VMCS_GUEST_RIP, 0x00000000); // Entry point of container
    VmxWrite(VMCS_GUEST_RSP, 0xBFFFFFFF); // Stack top

    // 4. Link Pointer
    VmxWrite(VMCS_GUEST_VMCS_LINK_PTR, ~0ULL);

    return STATUS_SUCCESS;
}
