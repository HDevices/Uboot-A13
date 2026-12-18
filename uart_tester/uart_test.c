#include <stdint.h>

#define CCU_BASE        0x01C20000
#define APB2_CLK_GATING (CCU_BASE + 0x068) /* APB2 Gating Register */
#define APB2_RESET      (CCU_BASE + 0x2D8) /* APB2 Reset Register */

#define PIO_BASE        0x01C20800
#define PB_CFG2         (*(volatile uint32_t *)(PIO_BASE + 0x02C))
#define PF_CFG0         (*(volatile uint32_t *)(PIO_BASE + 0x0B4))
#define PG_CFG0         (*(volatile uint32_t *)(PIO_BASE + 0x0DC))

#define UART0_BASE      0x01C28000
#define UART1_BASE      0x01C28400

#define UART_RBR(b)     (*(volatile uint32_t *)((b) + 0x00))
#define UART_THR(b)     (*(volatile uint32_t *)((b) + 0x00))
#define UART_DLL(b)     (*(volatile uint32_t *)((b) + 0x00))
#define UART_DLH(b)     (*(volatile uint32_t *)((b) + 0x04))
#define UART_IER(b)     (*(volatile uint32_t *)((b) + 0x04))
#define UART_IIR(b)     (*(volatile uint32_t *)((b) + 0x08))
#define UART_FCR(b)     (*(volatile uint32_t *)((b) + 0x08))
#define UART_LCR(b)     (*(volatile uint32_t *)((b) + 0x0C))
#define UART_MCR(b)     (*(volatile uint32_t *)((b) + 0x10))
#define UART_LSR(b)     (*(volatile uint32_t *)((b) + 0x14))

static void delay(volatile uint32_t count) {
    while (count--) {
        __asm__ __volatile__("nop");
    }
}

static void uart_init(uint32_t base) {
    /* Deshabilitar interrupciones */
    UART_IER(base) = 0x00;

    /* Activar DLAB (Divisor Latch Access Bit) en LCR para setear baudrate */
    UART_LCR(base) = 0x83; /* 8 bits, no parity, 1 stop bit, DLAB=1 */

    /* Baudrate 115200 a 24MHz APB clock: Divisor = 24000000 / (16 * 115200) = 13 (0x0D) */
    UART_DLL(base) = 0x0D;
    UART_DLH(base) = 0x00;

    /* Desactivar DLAB */
    UART_LCR(base) = 0x03;

    /* Habilitar y resetear FIFOs */
    UART_FCR(base) = 0x07;

    /* Configurar modem control RTS/DTR */
    UART_MCR(base) = 0x03;
}

static void uart_putc(uint32_t base, char c) {
    /* Esperar hasta que el Transmit Holding Register esté vacío (LSR bit 5 THRE) */
    while (!(UART_LSR(base) & (1 << 5)));
    UART_THR(base) = c;
}

static void uart_puts(uint32_t base, const char *s) {
    while (*s) {
        if (*s == '\n') {
            uart_putc(base, '\r');
        }
        uart_putc(base, *s++);
    }
}

void main(void) {
    /* 1. Habilitar Clocks y Quitar Reset para UART0 y UART1 en CCU */
    *(volatile uint32_t *)APB2_CLK_GATING |= (1 << 16) | (1 << 17) | (1 << 18) | (1 << 19) | (1 << 20) | (1 << 21);
    *(volatile uint32_t *)APB2_RESET      |= (1 << 16) | (1 << 17) | (1 << 18) | (1 << 19) | (1 << 20) | (1 << 21);

    /* 2. Configurar GPIOs:
     * - UART1: PG3 (Pin 151) -> Fun 2 (UART1_TX), PG4 (Pin 152) -> Fun 2 (UART1_RX)
     *   PG_CFG0: PG3 bits[14:12] = 010 (0x2), PG4 bits[18:16] = 010 (0x2)
     */
    PG_CFG0 = (PG_CFG0 & ~((0x7 << 12) | (0x7 << 16))) | (0x2 << 12) | (0x2 << 16);

    /* - UART0 (Alternativa 1): PB19 / PB20 -> Fun 2 */
    PB_CFG2 = (PB_CFG2 & ~((0x7 << 12) | (0x7 << 16))) | (0x2 << 12) | (0x2 << 16);

    /* - UART0 (Alternativa 2): PF2 / PF4 -> Fun 4 */
    PF_CFG0 = (PF_CFG0 & ~((0x7 << 8) | (0x7 << 16))) | (0x4 << 8) | (0x4 << 16);

    /* 3. Inicializar UART0 y UART1 */
    uart_init(UART0_BASE);
    uart_init(UART1_BASE);

    uint32_t count = 0;

    /* 4. Enviar señal de vida continua en bucle */
    while (1) {
        uart_puts(UART1_BASE, "\r\n[A13 BAREMETAL UART1 (Pines 151/152)] -> FUNCIONA! Latido OK\r\n");
        uart_puts(UART0_BASE, "\r\n[A13 BAREMETAL UART0] -> FUNCIONA!\r\n");
        delay(1500000);
        count++;
    }
}
