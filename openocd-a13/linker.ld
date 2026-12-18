/* linker.ld */
MEMORY {
    SRAM (rwx) : ORIGIN = 0x00000000, LENGTH = 32K
}

ENTRY(_start)

SECTIONS {
    . = 0x00000000;
    .text : {
        KEEP(*(.text.startup)) /* Nuestro código de inicio va primero */
        *(.text)         /* Luego el código de C++ */
    } > SRAM
    .data : { *(.data) } > SRAM
    .bss  : { *(.bss)  } > SRAM
}