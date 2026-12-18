.global _start
.arm
_start:
    ldr sp, =0x7000    /* Configurar Stack Pointer en la SRAM */
    bl main
hang:
    b hang
