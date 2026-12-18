OUTPUT_FORMAT("elf32-littlearm", "elf32-littlearm", "elf32-littlearm")
OUTPUT_ARCH(arm)
ENTRY(_start)

MEMORY
{
    /* SRAM A1 de Allwinner A13 empieza en 0x00000000 (el BootROM salta a 0x00000000 o FEL a 0x2000) */
    sram (rwx) : ORIGIN = 0x00000000, LENGTH = 32K
}

SECTIONS
{
    . = 0x00000000;

    .text : {
        start.o (.text*)
        *(.text*)
        *(.rodata*)
    } > sram

    .data : {
        *(.data*)
    } > sram

    .bss : {
        *(.bss*)
        *(COMMON)
    } > sram
}
