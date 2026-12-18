TARGET := build/a13
CC := arm-none-eabi-gcc

CFLAGS := -mcpu=cortex-a8 -marm -mfloat-abi=soft \
          -ffreestanding -fno-builtin -fno-stack-protector \
          -O0 -g3 -Wall -Wextra
LDFLAGS := -T linker.ld -nostdlib -nostartfiles -Wl,--gc-sections

OBJECTS := build/start.o build/main.o

.PHONY: all clean

all: $(TARGET).elf

$(TARGET).elf: $(OBJECTS) linker.ld
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(OBJECTS)
	arm-none-eabi-objcopy -O binary $@ $(TARGET).bin

build/%.o: %.S
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

build/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf build
