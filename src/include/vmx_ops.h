#ifndef VMX_OPS_H
#define VMX_OPS_H

#include <ntddk.h>

// These intrinsics are available in standard WDK headers (intrin.h)
// But we define wrappers here for clarity and portability if needed.

static inline uint8_t VmxOn(uint64_t *vmxon_phys) {
    return __vmx_on(vmxon_phys);
}

static inline void VmxOff() {
    __vmx_off();
}

static inline uint8_t VmxClear(uint64_t *vmcs_phys) {
    return __vmx_vmclear(vmcs_phys);
}

static inline uint8_t VmxPtrLd(uint64_t *vmcs_phys) {
    return __vmx_vmptrld(vmcs_phys);
}

static inline uint8_t VmxRead(uint64_t field, uint64_t *value) {
    return __vmx_vmread(field, value);
}

static inline uint8_t VmxWrite(uint64_t field, uint64_t value) {
    return __vmx_vmwrite(field, value);
}

static inline uint8_t VmxLaunch() {
    return __vmx_vmlaunch();
}

static inline uint8_t VmxResume() {
    return __vmx_vmresume();
}

// Utility to adjust controls based on MSR capabilities
// (Bits that must be 1 are set, bits that must be 0 are cleared)
static inline uint32_t AdjustControl(uint32_t Ctls, uint64_t MsrValue) {
    uint32_t allowed0 = (uint32_t)MsrValue;
    uint32_t allowed1 = (uint32_t)(MsrValue >> 32);
    
    Ctls &= allowed1;
    Ctls |= allowed0;
    
    return Ctls;
}

#endif // VMX_OPS_H
