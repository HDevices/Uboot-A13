.syntax unified
.text
.global _start
.arm

_start:
    b reset
    .org 0x04
    .ascii "eGON.BT0"
    .word 0x00000000        /* Checksum */
    .word 0x00002000        /* Longitud */
    .ascii "SPL\x02\x00\x00\x00"
    .org 0x20

reset:
    /* Configurar Stack Pointer */
    ldr sp, =0x7000

    /* 1. CCU: Habilitar Clocks y Quitar Reset a UART0 y UART1 */
    ldr r0, =0x01C20068     /* APB2_CLK_GATING */
    ldr r1, [r0]
    ldr r2, =((1 << 16) | (1 << 21))
    orr r1, r1, r2
    str r1, [r0]

    ldr r0, =0x01C202D8     /* APB2_RESET */
    ldr r1, [r0]
    orr r1, r1, r2
    str r1, [r0]

    /* 2. PIO: Configurar PG3 (Pin 152 / TX) y PG4 (Pin 151 / RX) como UART1 (Función 4: 0b100) */
    ldr r0, =0x01C208DC     /* PG_CFG0 */
    ldr r1, [r0]
    ldr r2, =((0x7 << 12) | (0x7 << 16))
    bic r1, r1, r2
    ldr r2, =((0x4 << 12) | (0x4 << 16))
    orr r1, r1, r2
    str r1, [r0]

    /* Activar Pull-Up en PG3 y PG4 */
    ldr r0, =0x01C208F4     /* PG_PULL0 */
    ldr r1, [r0]
    ldr r2, =((0x3 << 6) | (0x3 << 8))
    bic r1, r1, r2
    ldr r2, =((0x1 << 6) | (0x1 << 8))
    orr r1, r1, r2
    str r1, [r0]

    /* Configurar también PB19/PB20 para UART0 */
    ldr r0, =0x01C2082C     /* PB_CFG2 */
    ldr r1, [r0]
    ldr r2, =((0x7 << 12) | (0x7 << 16))
    bic r1, r1, r2
    ldr r2, =((0x2 << 12) | (0x2 << 16))
    orr r1, r1, r2
    str r1, [r0]

    /* 3. Inicializar UART1 (0x01C28400) a 115200 Baudios */
    ldr r4, =0x01C28400     /* UART1 Base */
    mov r1, #0
    str r1, [r4, #4]        /* IER = 0 */
    mov r1, #0x83           /* LCR = DLAB | 8N1 */
    str r1, [r4, #12]
    mov r1, #13             /* DLL = 13 (0x0D) para 115200 */
    str r1, [r4, #0]
    mov r1, #0              /* DLH = 0 */
    str r1, [r4, #4]
    mov r1, #0x03           /* LCR = 8N1 (DLAB off) */
    str r1, [r4, #12]
    mov r1, #0x07           /* FCR = FIFO Enable/Reset */
    str r1, [r4, #8]

    /* 4. Inicializar UART0 (0x01C28000) a 115200 Baudios */
    ldr r5, =0x01C28000     /* UART0 Base */
    mov r1, #0
    str r1, [r5, #4]
    mov r1, #0x83
    str r1, [r5, #12]
    mov r1, #13
    str r1, [r5, #0]
    mov r1, #0
    str r1, [r5, #4]
    mov r1, #0x03
    str r1, [r5, #12]
    mov r1, #0x07
    str r1, [r5, #8]

loop_main:
    adr r0, msg_uart1
    bl print_uart1
    adr r0, msg_uart0
    bl print_uart0

    /* Delay */
    ldr r1, =1500000
delay_loop:
    subs r1, r1, #1
    bne delay_loop

    b loop_main

/* Rutina de impresión UART1 (r4 = 0x01C28400) */
print_uart1:
    ldrb r1, [r0], #1
    cmp r1, #0
    bxeq lr
    cmp r1, #10
    bne 1f
    mov r2, #13
    bl putc_uart1
1:
    mov r2, r1
    bl putc_uart1
    b print_uart1

putc_uart1:
    ldr r3, [r4, #20]       /* LSR */
    tst r3, #0x40           /* TEMT */
    beq putc_uart1
    str r2, [r4, #0]        /* THR */
    bx lr

/* Rutina de impresión UART0 (r5 = 0x01C28000) */
print_uart0:
    ldrb r1, [r0], #1
    cmp r1, #0
    bxeq lr
    cmp r1, #10
    bne 2f
    mov r2, #13
    bl putc_uart0
2:
    mov r2, r1
    bl putc_uart0
    b print_uart0

putc_uart0:
    ldr r3, [r5, #20]
    tst r3, #0x40
    beq putc_uart0
    str r2, [r5, #0]
    bx lr

.align 2
msg_uart1:
    .asciz "\r\n[UART1 - Pin 152 TX (PG3)] Hello from Allwinner A13 iNet-86VE!\r\n"
msg_uart0:
    .asciz "\r\n[UART0 - PB19 TX] Hello from Allwinner A13!\r\n"
