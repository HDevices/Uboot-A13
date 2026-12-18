#!/usr/bin/env bash
# ==============================================================================
# Script automatizado: Compilar main.c y Flashear al vuelo en modo FEL (A13)
# ==============================================================================

set -e

DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$DIR"

# Toolchain
TOOLCHAIN_DIR="/home/dev/toolchain/bin"
if [ -d "$TOOLCHAIN_DIR" ]; then
    export PATH="$TOOLCHAIN_DIR:$PATH"
fi

CC="arm-none-linux-gnueabihf-gcc"
LD="arm-none-linux-gnueabihf-ld"
OBJCOPY="arm-none-linux-gnueabihf-objcopy"

# Colores
GREEN="\033[1;32m"
BLUE="\033[1;34m"
CYAN="\033[1;36m"
YELLOW="\033[1;33m"
RED="\033[1;31m"
RESET="\033[0m"

echo -e "${CYAN}====================================================${RESET}"
echo -e "${GREEN}    ALLWINNER A13 - FEL LIVE COMPILER & RUNNER      ${RESET}"
echo -e "${CYAN}====================================================${RESET}"

# 1. Compilar
echo -e "${BLUE}[1/3] Compilando main.c...${RESET}"
$CC -Wall -Wextra -Os -fno-builtin -ffreestanding -nostdlib -mcpu=cortex-a8 -c start.S -o start.o
$CC -Wall -Wextra -Os -fno-builtin -ffreestanding -nostdlib -mcpu=cortex-a8 -c main.c -o main.o
$LD -T memoria.lds -nostdlib start.o main.o -o firmware.elf
$OBJCOPY -O binary firmware.elf firmware.bin
echo -e "${GREEN}✓ Compilación completada: firmware.bin ($(stat -c%s firmware.bin) bytes)${RESET}"

# 2. Verificar conexión FEL
echo -e "\n${BLUE}[2/3] Buscando tablet Allwinner A13 en modo FEL (USB OTG)...${RESET}"

if ! sunxi-fel version 2>/dev/null; then
    echo -e "${YELLOW}>> No se detectó la tablet en modo FEL.${RESET}"
    echo -e "${YELLOW}>> Conecta el cable USB OTG y enciende la tablet con el botón de recovery/volumen.${RESET}"
    echo -e "${CYAN}Esperando conexión USB FEL... (Presiona Ctrl+C para cancelar)${RESET}"
    
    while ! sunxi-fel version 2>/dev/null; do
        sleep 1
    done
fi

FEL_INFO=$(sunxi-fel version 2>/dev/null)
echo -e "${GREEN}✓ ¡Tablet detectada con éxito!${RESET}"
echo -e "  $FEL_INFO"

# 3. Enviar a SRAM y ejecutar
echo -e "\n${BLUE}[3/3] Escribiendo en SRAM (0x2000) y ejecutando...${RESET}"
sunxi-fel write 0x2000 firmware.bin
sunxi-fel exe 0x2000

echo -e "\n${GREEN}====================================================${RESET}"
echo -e "${GREEN}✓ ¡Código ejecutándose en la tablet en vivo!        ${RESET}"
echo -e "${GREEN}====================================================${RESET}"
echo -e "${CYAN}Abre tu terminal serie (115200 baudios):${RESET}"
echo -e "  picocom -b 115200 /dev/ttyUSB0\n"
