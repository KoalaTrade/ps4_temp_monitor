CC      := clang
LD      := ld.lld
OBJCOPY := llvm-objcopy

CFLAGS  := -target x86_64-pc-freebsd12-elf -fPIC -O2 -ffreestanding -fno-builtin -nostdlib -Wall
LDFLAGS := -T payload.x -nostdlib

TARGET  := ps4_temp_monitor.bin
ELF     := ps4_temp_monitor.elf
OBJS    := crt0.o main.o

all: $(TARGET)

$(TARGET): $(ELF)
	$(OBJCOPY) -O binary $< $@

$(ELF): $(OBJS)
	$(LD) $(LDFLAGS) -o $@ $^

crt0.o: crt0.s
	$(CC) $(CFLAGS) -c $< -o $@

main.o: main.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(ELF) $(TARGET)
