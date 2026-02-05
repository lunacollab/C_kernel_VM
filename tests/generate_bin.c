#include <stdio.h>
#include <stdlib.h>

// Machine Code for the Assembly above (BITS 64)
// mov dx, 0x3F8      -> 66 BA F8 03
// mov al, 'H'        -> B0 48
// out dx, al         -> EE
// ...
// hlt                -> F4
// jmp start          -> EB F0 (short jump back)

unsigned char payload[] = {
    // MOV DX, 0x3F8
    0x66, 0xBA, 0xF8, 0x03,
    
    // 'H'
    0xB0, 0x48, 0xEE,
    // 'E'
    0xB0, 0x45, 0xEE,
    // 'L'
    0xB0, 0x4C, 0xEE,
    // 'L'
    0xB0, 0x4C, 0xEE,
    // 'O'
    0xB0, 0x4F, 0xEE,
    // ' '
    0xB0, 0x20, 0xEE,
    // 'C'
    0xB0, 0x43, 0xEE,
    // 'V'
    0xB0, 0x56, 0xEE,
    // 'M'
    0xB0, 0x4D, 0xEE,

    // HLT
    0xF4,
    
    // JMP -2 (infinite loop to HLT)
    0xEB, 0xFD
};

int main() {
    FILE* f = fopen("test_payload.bin", "wb");
    if (!f) {
        printf("Failed to create file.\n");
        return 1;
    }
    fwrite(payload, 1, sizeof(payload), f);
    fclose(f);
    printf("Generated test_payload.bin successfully.\n");
    return 0;
}
