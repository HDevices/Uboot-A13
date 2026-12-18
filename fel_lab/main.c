#include <stdint.h>

#define REG(addr) (*(volatile uint32_t *)(addr))

/* =============================================================================
 * REGISTROS DE HARDWARE ALLWINNER A13
 * ============================================================================= */
#define CCU_BASE          0x01C20000
#define APB2_CLK_GATING   (CCU_BASE + 0x068)
#define APB2_RESET        (CCU_BASE + 0x2D8)

#define PIO_BASE          0x01C20800
#define PG_CFG0           (PIO_BASE + 0x0DC) /* PG3 bits[14:12], PG4 bits[18:16] */
#define PG_DATA           (PIO_BASE + 0x0E8) /* PG3 bit 3, PG4 bit 4 */
#define PG_PULL0          (PIO_BASE + 0x0F4) /* Pull up/down */

#define UART1_BASE        0x01C28400
#define UART1_THR         REG(UART1_BASE + 0x00)
#define UART1_DLL         REG(UART1_BASE + 0x00)
#define UART1_DLH         REG(UART1_BASE + 0x04)
#define UART1_IER         REG(UART1_BASE + 0x04)
#define UART1_FCR         REG(UART1_BASE + 0x08)
#define UART1_LCR         REG(UART1_BASE + 0x0C)
#define UART1_LSR         REG(UART1_BASE + 0x14)

/* Delay calibrado para bucles de retardo */
static void delay_cycles(volatile uint32_t n) {
    while (n--) {
        __asm__ __volatile__("nop");
    }
}

/* =============================================================================
 * BIT-BANGING UART (Emulación por software pura en GPIO)
 * ============================================================================= */
/* Con CPU a ~24MHz/100MHz en FEL, este delay genera aproximadamente ~9600 / 115200 baudios */
static void bitbang_delay(void) {
    volatile int i = 250;
    while (i--) __asm__ __volatile__("nop");
}

static void bitbang_putc(uint32_t pin_mask, char c) {
    /* Bit de inicio (Start bit: LOW / 0V) */
    REG(PG_DATA) &= ~pin_mask;
    bitbang_delay();

    /* 8 bits de datos (LSB primero) */
    for (int i = 0; i < 8; i++) {
        if (c & (1 << i)) {
            REG(PG_DATA) |= pin_mask;  /* HIGH (3.3V) */
        } else {
            REG(PG_DATA) &= ~pin_mask; /* LOW (0V) */
        }
        bitbang_delay();
    }

    /* Bit de parada (Stop bit: HIGH / 3.3V) */
    REG(PG_DATA) |= pin_mask;
    bitbang_delay();
    bitbang_delay();
}

static void bitbang_puts(uint32_t pin_mask, const char *s) {
    while (*s) {
        if (*s == '\n') bitbang_putc(pin_mask, '\r');
        bitbang_putc(pin_mask, *s++);
    }
}

/* =============================================================================
 * HARDWARE UART
 * ============================================================================= */
static void hw_uart1_init(void) {
    /* 1. Habilitar clock y reset para UART1 */
    REG(APB2_CLK_GATING) |= (1 << 21);
    REG(APB2_RESET)      |= (1 << 21);

    /* 2. Configurar PG3 (Pin 152) y PG4 (Pin 151) como UART1 (Función 4: 100) */
    REG(PG_CFG0) = (REG(PG_CFG0) & ~((0x7 << 12) | (0x7 << 16))) | (0x4 << 12) | (0x4 << 16);

    /* 3. Inicializar 115200 8N1 */
    UART1_IER = 0x00;
    UART1_LCR = 0x83; // DLAB = 1
    UART1_DLL = 0x0D; // 24MHz / (16 * 115200) = 13 (0x0D)
    UART1_DLH = 0x00;
    UART1_LCR = 0x03; // DLAB = 0 (8N1)
    UART1_FCR = 0x07; // FIFO reset
}

static void hw_uart1_puts(const char *s) {
    while (*s) {
        if (*s == '\n') {
            while (!(UART1_LSR & (1 << 5)));
            UART1_THR = '\r';
        }
        while (!(UART1_LSR & (1 << 5)));
        UART1_THR = *s++;
    }
}

/* =============================================================================
 * MAIN DIAGNOSTICO TOTAL
 * ============================================================================= */
void main(void) {
    /* -------------------------------------------------------------
     * FASE 1: Bit-Banging GPIO en Pines 152 (PG3) y 151 (PG4)
     * ------------------------------------------------------------- */
    /* Configurar PG3 (bit 14:12) y PG4 (bit 18:16) como Salidas GPIO (001) */
    REG(PG_CFG0) = (REG(PG_CFG0) & ~((0x7 << 12) | (0x7 << 16))) | (0x1 << 12) | (0x1 << 16);
    /* Activar Pull-Up interna */
    REG(PG_PULL0) = (REG(PG_PULL0) & ~((0x3 << 6) | (0x3 << 8))) | (0x1 << 6) | (0x1 << 8);

    /* Estado inicial en ALTO (Idle de UART = 3.3V) */
    REG(PG_DATA) |= (1 << 3) | (1 << 4);
    delay_cycles(100000);

    /* Enviar 10 ráfagas por software por ambos pines (151 y 152) */
    for (int i = 0; i < 5; i++) {
        bitbang_puts((1 << 3), "\r\n[PIN 152 - PG3] HOLA DESDE BITBANG SOFTWARE!\r\n");
        bitbang_puts((1 << 4), "\r\n[PIN 151 - PG4] HOLA DESDE BITBANG SOFTWARE!\r\n");
        delay_cycles(500000);
    }

    /* -------------------------------------------------------------
     * FASE 2: Modo Hardware UART1 en bucle continuo
     * ------------------------------------------------------------- */
    hw_uart1_init();

    while (1) {
        hw_uart1_puts("\r\n[A13 HW UART1 (Pines 151/152)] -> FUNCIONANDO A 115200 BAUD!\r\n");
        delay_cycles(1000000);
    }
}
