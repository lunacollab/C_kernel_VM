; vmx_launch.asm
; This assembly file handles the low-level VMLAUNCH/VMRESUME and VM-EXIT Context Switching.
; It is CRITICAL for system stability. Without this, Host registers (RSP, RBX, RBP, etc.) are lost.

.code

extern VmmVmExitHandler : proc

; =========================================================================================
; AsmLaunchVm(PVOID HostStackTop, PVOID GuestState)
; RCX = HostStackTop (Where we save our state manually if needed, or just standard stack)
; RDX = Ptr to VCPU struct (Not strictly used directly here if we stored it in Scratch structure)
; =========================================================================================
AsmLaunchVm PROC
    ; 1. Save Host Non-Volatile Registers (Callee-Saved)
    ; Windows x64 ABI requires: RBX, RBP, RDI, RSI, R12, R13, R14, R15 to be preserved.
    push rbx
    push rbp
    push rdi
    push rsi
    push r12
    push r13
    push r14
    push r15

    ; 2. Execute VMLAUNCH
    ; If successful, the CPU jumps to Guest RIP.
    ; If it fails, it falls through to the next instruction (CF=1 or ZF=1).
    vmlaunch

    ; 3. Error Handling (If we are here, VMLAUNCH failed immediately)
    ; Restore registers and return error
    pop r15
    pop r14
    pop r13
    pop r12
    pop rsi
    pop rdi
    pop rbp
    pop rbx
    
    ; Return non-zero to indicate launch failure (e.g. 1)
    mov rax, 1 
    ret
AsmLaunchVm ENDP

; =========================================================================================
; VM-Exit Entry Point
; The VMCS "HOST_RIP" field must point HERE.
; When VM exits, CPU jumps here with interrupts disabled.
; =========================================================================================
AsmVmExitEntryPoint PROC
    ; 1. Context Save (Host State is already partially restored by CPU from VMCS Host Field)
    ; But we need to save Guest GPRs if we want to emulate instructions properly.
    ; For a simple container, we might not need all GPRs if we don't emulate MMIO.
    ; But to be safe, let's just make space.
    
    ; Note: The stack here is the HOST Stack defined in VMCS_HOST_RSP.
    
    ; Save Guest Volatile Registers (RAX, RCX, RDX, R8-R11) if needed for emulation
    push rax
    push rcx
    push rdx
    
    ; 2. Call C Handler
    ; The VCPU pointer was stored at [RSP] by logic in VcpuCreate/VMCS setup.
    mov rcx, [rsp] ; Load Vcpu pointer into 1st arg (Win x64 ABI)
    
    sub rsp, 20h ; Shadow space for C call
    call VmmVmExitHandler
    add rsp, 20h
    
    ; 3. Restore Context
    pop rdx
    pop rcx
    pop rax
    
    ; 4. Resume VM
    ; Check if Handler asked to STOP (RAX from C function return).
    test rax, rax
    jnz StopVm
    
    ; Resume
    vmresume
    
    ; If VMRESUME fails
    jmp VmResumeFailed

StopVm:
    ; We need to return to the caller of AsmLaunchVm.
    ; This is tricky because "AsmLaunchVm" stack frame is buried under the VMCS Host RSP logic.
    ; Usually, we do a "VmOff" and manual Stack switch back.
    ; For this prototype, we issue a specific Panic or Jump.
    
    ; Simplified: Just halt for now as we don't have full stack unwinding logic implemented yet.
    int 3

VmResumeFailed:
    int 3 ; Breakpoint

AsmVmExitEntryPoint ENDP

END
