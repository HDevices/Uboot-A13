ENTRY(_start)
SECTIONS
{
    . = 0x00002000;
    .text : { *(.text*) }
    .rodata : { *(.rodata*) }
    .data : { *(.data*) }
    .bss : { *(.bss*) }
}
