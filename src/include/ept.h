#ifndef EPT_H
#define EPT_H

#include "common_types.h"

// EPT Page Map Level 4 Entry (PML4E)
typedef union _EPT_PML4E {
    uint64_t All;
    struct {
        uint64_t Read : 1;           // Bit 0
        uint64_t Write : 1;          // Bit 1
        uint64_t Execute : 1;        // Bit 2
        uint64_t Reserved1 : 5;      // Bits 3-7
        uint64_t Accessed : 1;       // Bit 8
        uint64_t Dirty : 1;          // Bit 9
        uint64_t UserModeExec : 1;   // Bit 10
        uint64_t Available : 1;      // Bit 11
        uint64_t PdpteAddr : 40;     // Bits 12-51
        uint64_t Reserved2 : 11;     // Bits 52-62
        uint64_t SuppressPf : 1;     // Bit 63
    } Fields;
} EPT_PML4E, *PEPT_PML4E;

// EPT Page Directory Pointer Entry (PDPTE)
typedef union _EPT_PDPTE {
    uint64_t All;
    struct {
        uint64_t Read : 1;
        uint64_t Write : 1;
        uint64_t Execute : 1;
        uint64_t MemoryType : 3;
        uint64_t IgnorePat : 1;
        uint64_t PageSize : 1;       // Must be 1 for 1GB page
        uint64_t Accessed : 1;
        uint64_t Dirty : 1;
        uint64_t UserModeExec : 1;
        uint64_t Available : 1;
        uint64_t PhysAddr : 40;
        uint64_t Reserved : 11;
        uint64_t SuppressPf : 1;
    } Fields;
} EPT_PDPTE, *PEPT_PDPTE;

// EPT Page Directory Entry (PDE)
typedef union _EPT_PDE {
    uint64_t All;
    struct {
        uint64_t Read : 1;
        uint64_t Write : 1;
        uint64_t Execute : 1;
        uint64_t MemoryType : 3;
        uint64_t IgnorePat : 1;
        uint64_t PageSize : 1;       // Must be 1 for 2MB page
        uint64_t Accessed : 1;
        uint64_t Dirty : 1;
        uint64_t UserModeExec : 1;
        uint64_t Available : 1;
        uint64_t PhysAddr : 40;
        uint64_t Reserved : 11;
        uint64_t SuppressPf : 1;
    } Fields;
} EPT_PDE, *PEPT_PDE;

// EPT Page Table Entry (PTE)
typedef union _EPT_PTE {
    uint64_t All;
    struct {
        uint64_t Read : 1;
        uint64_t Write : 1;
        uint64_t Execute : 1;
        uint64_t MemoryType : 3;
        uint64_t IgnorePat : 1;
        uint64_t Reserved1 : 1;      // Must be 0
        uint64_t Accessed : 1;
        uint64_t Dirty : 1;
        uint64_t UserModeExec : 1;
        uint64_t Available : 1;
        uint64_t PhysAddr : 40;
        uint64_t Reserved2 : 11;
        uint64_t SuppressPf : 1;
    } Fields;
} EPT_PTE, *PEPT_PTE;

#endif // EPT_H
