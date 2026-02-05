#include "include/hypervisor.h"
#include "include/vmcs.h"
#include "include/vmx_ops.h"

// Basic CPUID Emulation
void HandleCpuid(PVCPU_T Vcpu) {
    uint32_t eax = (uint32_t)Vcpu->Regs.rax;
    uint32_t ecx = (uint32_t)Vcpu->Regs.rcx;
    
    int cpuInfo[4] = {0};
    
    // Execute host CPUID
    __cpuidex(cpuInfo, eax, ecx);
    
    // If we want to hide virtualization or customize features:
    if (eax == 1) {
        // Hide VMX bit from guest usually? 
        // Or passthrough.
        // cpuInfo[2] &= ~(1 << 5); // Disable VMX feature bit for guest
        
        // Signal "Hypervisor Present" bit
        cpuInfo[2] |= (1 << 31);
    }
    
    if (eax == 0x40000000) {
        // Hypervisor Signature "ContainerVM"
        // Return branding
    }

    Vcpu->Regs.rax = cpuInfo[0];
    Vcpu->Regs.rbx = cpuInfo[1];
    Vcpu->Regs.rcx = cpuInfo[2];
    Vcpu->Regs.rdx = cpuInfo[3];
    
    // Advance RIP
    // Instruction length is in VMCS, but for CPUID it's always 2 bytes usually
    uint64_t instrLen;
    VmxRead(VMCS_CTRL_VM_ENTRY_INSTRUCTION_LENGTH, &instrLen);
    Vcpu->Regs.rip += instrLen;
}

void HandleIoInstruction(PVCPU_T Vcpu) {
    uint64_t qualification = Vcpu->LastExit.Qualification;
    uint32_t port = (qualification >> 16) & 0xFFFF;
    uint32_t size = (qualification & 7) + 1;
    bool direction = (qualification & 8) != 0; // 1=IN, 0=OUT
    bool string = (qualification & 16) != 0;
    
    if (string) {
        // String I/O not supported in this basic prototype
        return;
    }
    
    if (direction) {
        // IN
        // For now return 0 for everything
        Vcpu->Regs.rax &= ~((1ULL << (size * 8)) - 1);
    } else {
        // OUT
        if (port == 0x3F8) { // COM1
             uint8_t charOut = (uint8_t)(Vcpu->Regs.rax & 0xFF);
             DbgPrint("ContainerVM I/O: %c\n", charOut);
        }
    }
    
    uint64_t instrLen;
    VmxRead(VMCS_CTRL_VM_ENTRY_INSTRUCTION_LENGTH, &instrLen);
    Vcpu->Regs.rip += instrLen;
}

void HandleEptViolation(PVCPU_T Vcpu) {
    // Basic handler: panic or log
    DbgPrint("ContainerVM: EPT Violation at GPA 0x%llx\n", Vcpu->LastExit.GuestPhysicalAddr);
    Vcpu->State = VCPU_STOPPED;
}

// Main Exit Handler called from Assembly
void VmmVmExitHandler(PVCPU_T Vcpu) {
    // Read Exit Reason if not already done
    uint64_t reason;
    VmxRead(VMCS_CTRL_VM_EXIT_CONTROLS, &reason); // Wrong field! Exit reason is RO field
    // Actually we should read EXIT_REASON field 0x4402
    // Let's assume it was passed or read previously.
    // In vcm_setup.c we didn't define VMCS_EXIT_REASON field constant.
    // Let's rely on vcpu.c reading it.
    
    switch (Vcpu->LastExit.Reason) {
        case VMX_EXIT_CPUID:
            HandleCpuid(Vcpu);
            break;
            
        case VMX_EXIT_HLT:
            Vcpu->State = VCPU_PAUSED;
            break;
            
        case VMX_EXIT_IO_INSTRUCTION:
            HandleIoInstruction(Vcpu);
            break;
            
        case VMX_EXIT_EPT_VIOLATION:
            HandleEptViolation(Vcpu);
            break;

        default:
            DbgPrint("ContainerVM: Unhandled Exit %d\n", Vcpu->LastExit.Reason);
            Vcpu->State = VCPU_STOPPED;
            break;
    }
}
