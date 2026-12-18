CC = arm-none-linux-gnueabihf-gcc
LD = arm-none-linux-gnueabihf-ld
OBJCOPY = arm-none-linux-gnueabihf-objcopy

CFLAGS = -Wall -Wextra -Os -fno-builtin -ffreestanding -nostdlib -mcpu=cortex-a8 -marm
LDFLAGS = -T link.lds -nostdlib

MKSUNXIBOOT = ../u-boot/tools/mksunxiboot

all: uart_test_fel.bin uart_test_sd.bin

start.o: start.S
	$(CC) $(CFLAGS) -c start.S -o start.o

uart_test.o: uart_test.c
	$(CC) $(CFLAGS) -c uart_test.c -o uart_test.o

uart_test.elf: start.o uart_test.o link.lds
	$(LD) $(LDFLAGS) start.o uart_test.o -o uart_test.elf

# Binario raw para cargar en FEL con: sunxi-fel write 0x0 uart_test_fel.bin ; sunxi-fel exe 0x0
uart_test_fel.bin: uart_test.elf
	$(OBJCOPY) -O binary uart_test.elf uart_test_fel.bin

# Binario con cabecera eGON.BT0 para bootear directo desde SD (offset 8KB / seek=8)
uart_test_sd.bin: uart_test_fel.bin
	$(MKSUNXIBOOT) uart_test_fel.bin uart_test_sd.bin

clean:
	rm -f *.o *.elf *.bin

.PHONY: all clean
