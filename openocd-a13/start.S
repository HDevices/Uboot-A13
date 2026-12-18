.section .text.startup
.global _start

_start:
    /* Colocamos el Stack Pointer al final de los 32KB de la SRAM (0x00000000 + 32KB = 0x00008000) */
    ldr sp, =0x00008000
    
    /* Saltamos a la función main en C++ */
    bl main

hang:
    /* Bucle infinito si main retorna, para que el CPU no ejecute basura */
    b hang