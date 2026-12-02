OBJECTS = source/loader.o \
	          source/io.o \
	          source/kmain.o \
	          source/ckernel.o \
	          source/kstring.o \
	          source/terminal.o \
	          drivers/framebuffer.o \
	          drivers/hardware_interrupt_enabler.o \
	          drivers/interrupt_asm.o \
	          drivers/interrupt_handlers.o \
	          drivers/interrupts.o \
	          drivers/keyboard.o \
	          drivers/input.o \
	          drivers/pic.o

CC      = gcc
CFLAGS  = -I. -Isource -Idrivers -m32 -ffreestanding -fno-pie -nostdlib -nostdinc \
	          -fno-builtin -fno-stack-protector -fno-asynchronous-unwind-tables \
	          -nostartfiles -nodefaultlibs -Wall -Wextra -c
LDFLAGS = -T ./source/link.ld -melf_i386 -z noexecstack
AS      = nasm
ASFLAGS = -f elf

QEMU      = qemu-system-i386
# Telnet monitor port. Derived from your user id so users on a shared machine
# do not clash on one fixed port. Override with: make run MON_PORT=45455
MON_PORT ?= $(shell echo $$((20000 + $$(id -u) % 40000)))

all: os.iso

kernel.elf: $(OBJECTS)
	ld $(LDFLAGS) $(OBJECTS) -o kernel.elf

os.iso: kernel.elf
	cp kernel.elf iso/boot/kernel.elf
	cp /opt/os/stage2_eltorito iso/boot/grub/stage2_eltorito
	genisoimage -R -b boot/grub/stage2_eltorito -no-emul-boot \
	    -boot-load-size 4 -A os -input-charset utf8 -quiet \
	    -boot-info-table -o os.iso iso

# Kill any QEMU left over from a previous run (frees the monitor port).
# Linux truncates process names to 15 chars, so match "qemu-system-i38".
stop:
	-pkill -u $$(id -u) qemu-system-i38 2>/dev/null; sleep 0.5; true

# Curses mode (framebuffer + keyboard). Any old QEMU is stopped first.
# Quit: telnet localhost $(MON_PORT), then type: quit   (or run "make stop")
run: os.iso stop
	@echo "QEMU monitor on port $(MON_PORT): to quit, run 'telnet localhost $(MON_PORT)' then type 'quit' (or 'make stop')"
	$(QEMU) -display curses -monitor telnet::$(MON_PORT),server,nowait \
	    -serial mon:stdio -boot d -cdrom os.iso -m 32 -d cpu -D logQ.txt

# Headless run to check the CPU trace (Ctrl-C to stop), then: grep -i cafebabe logQ.txt
run-log: os.iso
	$(QEMU) -nographic -boot d -cdrom os.iso -m 32 -d cpu -D logQ.txt

%.o: %.c
	$(CC) $(CFLAGS) $< -o $@

%.o: %.asm
	$(AS) $(ASFLAGS) $< -o $@

%.o: %.s
	$(AS) $(ASFLAGS) $< -o $@

clean:
	rm -f source/*.o drivers/*.o kernel.elf os.iso logQ.txt iso/boot/kernel.elf iso/boot/grub/stage2_eltorito

.PHONY: all stop run run-log clean