; boot_test.asm
; Simple Flat Binary Payload for ContainerVM
; Origin: 0x7C00 (Standard Boot Sector) or 0x80000000 depending on where we set RIP
; Current Driver sets RIP to 0x80000000. 
; BUT TUI loads file to 0x7C00.
; So we need to ensure RIP points to where we load.
; For this test, let's assume we are running 64-bit code directly if VMCS is set to Long Mode.
; OR 16-bit Real Mode if we are simulating BIOS boot.

; Code in vmcs_setup.c sets Guest to:
;   CS Selector: 0x8 (Code Segment)
;   RIP: 0x80000000
;   Mode: 64-bit Long Mode (LMA = 1) if configured correctly.

; HOWEVER, typically "Load File" implies we are replacing the entry point.
; To make this test EASY and VISIBLE:
; We will write 64-bit assembly that writes "HELLO" to Serial Port 0x3F8.

BITS 64
ORG 0x80000000

start:
    ; Send 'H' to Serial Port 0x3F8
    mov dx, 0x3F8
    mov al, 'H'
    out dx, al
    
    mov al, 'E'
    out dx, al
    
    mov al, 'L'
    out dx, al

    mov al, 'L'
    out dx, al

    mov al, 'O'
    out dx, al
    
    mov al, ' '
    out dx, al
    
    mov al, 'C'
    out dx, al
    
    mov al, 'V'
    out dx, al
    
    mov al, 'M'
    out dx, al

    ; Infinite Loop (HLT causes VM Exit, which prints "HLT" in handler)
    hlt
    jmp start
