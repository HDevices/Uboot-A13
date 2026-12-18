.syntax unified
.text
.global _start
.arm

_start:
    /* Configurar stack pointer en la SRAM interna de A13 (0x7000) */
    ldr sp, =0x7000
    bl main

/* Bucle infinito si main retorna */
hang:
    b hang
