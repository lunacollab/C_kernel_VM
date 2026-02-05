#ifndef COMMON_TYPES_H
#define COMMON_TYPES_H

#include <ntddk.h>

typedef unsigned __int8  uint8_t;
typedef unsigned __int16 uint16_t;
typedef unsigned __int32 uint32_t;
typedef unsigned __int64 uint64_t;
typedef int bool;
#define true 1
#define false 0

// x86-64 General Purpose Registers
typedef struct _GUEST_REGS {
    uint64_t rax;
    uint64_t rcx;
    uint64_t rdx;
    uint64_t rbx;
    uint64_t rsp;
    uint64_t rbp;
    uint64_t rsi;
    uint64_t rdi;
    uint64_t r8;
    uint64_t r9;
    uint64_t r10;
    uint64_t r11;
    uint64_t r12;
    uint64_t r13;
    uint64_t r14;
    uint64_t r15;
    
    // Control
    uint64_t rip;
    uint64_t rflags;
} GUEST_REGS, *PGUEST_REGS;

// Segment Selector Attribute
typedef struct _SEGMENT_SELECTOR {
    uint16_t Selector;
    uint16_t Attributes;
    uint32_t Limit;
    uint64_t Base;
} SEGMENT_SELECTOR, *PSEGMENT_SELECTOR;

// Special Registers
typedef struct _SPECIAL_REGISTERS {
    uint64_t Cr0;
    uint64_t Cr2;
    uint64_t Cr3;
    uint64_t Cr4;
    uint64_t Dr7;
    uint64_t Rflags;
    uint64_t Rip;
} SPECIAL_REGISTERS, *PSPECIAL_REGISTERS;

#endif // COMMON_TYPES_H
