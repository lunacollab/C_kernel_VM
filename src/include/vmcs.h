#ifndef VMCS_H
#define VMCS_H

#include "common_types.h"

// VMCS Field Encodings
enum VMCS_FIELDS {
    // 16-Bit Guest State Fields
    VMCS_GUEST_ES_SELECTOR        = 0x0800,
    VMCS_GUEST_CS_SELECTOR        = 0x0802,
    VMCS_GUEST_SS_SELECTOR        = 0x0804,
    VMCS_GUEST_DS_SELECTOR        = 0x0806,
    VMCS_GUEST_FS_SELECTOR        = 0x0808,
    VMCS_GUEST_GS_SELECTOR        = 0x080A,
    VMCS_GUEST_LDTR_SELECTOR      = 0x080C,
    VMCS_GUEST_TR_SELECTOR        = 0x080E,

    // 64-Bit Guest State Fields
    VMCS_GUEST_VMCS_LINK_PTR      = 0x2800,
    VMCS_GUEST_DEBUGCTL           = 0x2802,
    VMCS_GUEST_PAT                = 0x2804,
    VMCS_GUEST_EFER               = 0x2806,
    VMCS_GUEST_PERF_GLOBAL_CTRL   = 0x2808,
    VMCS_GUEST_PDPTE0             = 0x280A,
    VMCS_GUEST_PDPTE1             = 0x280C,
    VMCS_GUEST_PDPTE2             = 0x280E,
    VMCS_GUEST_PDPTE3             = 0x2810,

    // 32-Bit Guest State Fields
    VMCS_GUEST_ES_LIMIT           = 0x4800,
    VMCS_GUEST_CS_LIMIT           = 0x4802,
    VMCS_GUEST_SS_LIMIT           = 0x4804,
    VMCS_GUEST_DS_LIMIT           = 0x4806,
    VMCS_GUEST_FS_LIMIT           = 0x4808,
    VMCS_GUEST_GS_LIMIT           = 0x480A,
    VMCS_GUEST_LDTR_LIMIT         = 0x480C,
    VMCS_GUEST_TR_LIMIT           = 0x480E,
    VMCS_GUEST_GDTR_LIMIT         = 0x4810,
    VMCS_GUEST_IDTR_LIMIT         = 0x4812,
    VMCS_GUEST_ES_AR_BYTES        = 0x4814,
    VMCS_GUEST_CS_AR_BYTES        = 0x4816,
    VMCS_GUEST_SS_AR_BYTES        = 0x4818,
    VMCS_GUEST_DS_AR_BYTES        = 0x481A,
    VMCS_GUEST_FS_AR_BYTES        = 0x481C,
    VMCS_GUEST_GS_AR_BYTES        = 0x481E,
    VMCS_GUEST_LDTR_AR_BYTES      = 0x4820,
    VMCS_GUEST_TR_AR_BYTES        = 0x4822,
    VMCS_GUEST_INTERRUPTIBILITY   = 0x4824,
    VMCS_GUEST_ACTIVITY_STATE     = 0x4826,
    VMCS_GUEST_SM_BASE            = 0x4828,
    VMCS_GUEST_SYSENTER_CS        = 0x482A,

    // Natural-Width Guest State Fields
    VMCS_GUEST_CR0                = 0x6800,
    VMCS_GUEST_CR3                = 0x6802,
    VMCS_GUEST_CR4                = 0x6804,
    VMCS_GUEST_ES_BASE            = 0x6806,
    VMCS_GUEST_CS_BASE            = 0x6808,
    VMCS_GUEST_SS_BASE            = 0x680A,
    VMCS_GUEST_DS_BASE            = 0x680C,
    VMCS_GUEST_FS_BASE            = 0x680E,
    VMCS_GUEST_GS_BASE            = 0x6810,
    VMCS_GUEST_LDTR_BASE          = 0x6812,
    VMCS_GUEST_TR_BASE            = 0x6814,
    VMCS_GUEST_GDTR_BASE          = 0x6816,
    VMCS_GUEST_IDTR_BASE          = 0x6818,
    VMCS_GUEST_DR7                = 0x681A,
    VMCS_GUEST_RSP                = 0x681C,
    VMCS_GUEST_RIP                = 0x681E,
    VMCS_GUEST_RFLAGS             = 0x6820,
    VMCS_GUEST_PENDING_DBG_EXCPT  = 0x6822,
    VMCS_GUEST_SYSENTER_ESP       = 0x6824,
    VMCS_GUEST_SYSENTER_EIP       = 0x6826,

    // Host State Fields
    VMCS_HOST_ES_SELECTOR         = 0x0C00,
    VMCS_HOST_CS_SELECTOR         = 0x0C02,
    VMCS_HOST_SS_SELECTOR         = 0x0C04,
    VMCS_HOST_DS_SELECTOR         = 0x0C06,
    VMCS_HOST_FS_SELECTOR         = 0x0C08,
    VMCS_HOST_GS_SELECTOR         = 0x0C0A,
    VMCS_HOST_TR_SELECTOR         = 0x0C0C,
    
    VMCS_HOST_CR0                 = 0x6C00,
    VMCS_HOST_CR3                 = 0x6C02,
    VMCS_HOST_CR4                 = 0x6C04,
    
    VMCS_HOST_FS_BASE             = 0x6C06,
    VMCS_HOST_GS_BASE             = 0x6C08,
    
    VMCS_HOST_RSP                 = 0x6C14,
    VMCS_HOST_RIP                 = 0x6C16,

    // Control Fields
    VMCS_CTRL_PIN_BASED           = 0x4000,
    VMCS_CTRL_PROCESSOR_BASED     = 0x4002,
    VMCS_CTRL_EXCEPTION_BITMAP    = 0x4004,
    VMCS_CTRL_PF_ERROR_CODE_MASK  = 0x4006,
    VMCS_CTRL_PF_ERROR_CODE_MATCH = 0x4008,
    VMCS_CTRL_CR3_TARGET_COUNT    = 0x400A,
    VMCS_CTRL_VM_EXIT_CONTROLS    = 0x400C,
    VMCS_CTRL_VM_EXIT_MSR_STORE_COUNT = 0x400E,
    VMCS_CTRL_VM_EXIT_MSR_LOAD_COUNT  = 0x4010,
    VMCS_CTRL_VM_ENTRY_CONTROLS   = 0x4012,
    VMCS_CTRL_VM_ENTRY_MSR_LOAD_COUNT = 0x4014,
    VMCS_CTRL_VM_ENTRY_INTR_INFO_FIELD = 0x4016,
    VMCS_CTRL_VM_ENTRY_EXCEPTION_ERROR_CODE = 0x4018,
    VMCS_CTRL_VM_ENTRY_INSTRUCTION_LENGTH = 0x401A,
    VMCS_CTRL_TPR_THRESHOLD       = 0x401C,
    VMCS_CTRL_SECONDARY_PROCESSOR_BASED = 0x401E,
    
    VMCS_CTRL_EPT_POINTER         = 0x201A,
    
    // Read-Only Data Fields
    VMCS_RO_VM_EXIT_REASON        = 0x4402,
    VMCS_RO_EXIT_QUALIFICATION    = 0x6400,
    VMCS_RO_GUEST_LINEAR_ADDR     = 0x640A,
    VMCS_RO_GUEST_PHYSICAL_ADDR   = 0x2400,
};

// VM Exit Reasons
#define VMX_EXIT_EXCEPTION              0
#define VMX_EXIT_EXTERNAL_INTERRUPT     1
#define VMX_EXIT_TRIPLE_FAULT           2
#define VMX_EXIT_INIT_SIGNAL            3
#define VMX_EXIT_SIPI                   4
#define VMX_EXIT_CPUID                  10
#define VMX_EXIT_HLT                    12
#define VMX_EXIT_INVD                   13
#define VMX_EXIT_INVLPG                 14
#define VMX_EXIT_RDPMC                  15
#define VMX_EXIT_RDTSC                  16
#define VMX_EXIT_VMCALL                 18
#define VMX_EXIT_VMLAUNCH               19
#define VMX_EXIT_VMRESUME               20
#define VMX_EXIT_IO_INSTRUCTION         30
#define VMX_EXIT_RDMSR                  31
#define VMX_EXIT_WRMSR                  32
#define VMX_EXIT_EPT_VIOLATION          48
#define VMX_EXIT_EPT_MISCONFIG          49

#endif // VMCS_H
