global loader                   ; entry symbol for ELF
extern kmain                    ; C entry point (source/kmain.c)

MAGIC_NUMBER      equ 0x1BADB002
FLAGS             equ 0x0
CHECKSUM          equ -MAGIC_NUMBER ; magic + flags + checksum = 0
KERNEL_STACK_SIZE equ 4096

section .bss
align 4
kernel_stack:                   ; reserve space for the C stack
    resb KERNEL_STACK_SIZE

section .data
align 8
gdt_start:
    dq 0x0000000000000000       ; null descriptor
    dq 0x00CF9A000000FFFF       ; 0x08: code, base 0, limit 4 GB, ring 0
    dq 0x00CF92000000FFFF       ; 0x10: data, base 0, limit 4 GB, ring 0
gdt_end:
gdt_descriptor:
    dw gdt_end - gdt_start - 1
    dd gdt_start

section .text
align 4
    dd MAGIC_NUMBER
    dd FLAGS
    dd CHECKSUM

loader:
    mov eax, 0xCAFEBABE         ; Task 1 (part 1): visible in qemu's -d cpu trace

    ; Load our own GDT so that selector 0x08 (used by the IDT entries) is
    ; guaranteed to be a flat 32-bit kernel code segment.
    lgdt [gdt_descriptor]
    jmp 0x08:.reload_cs         ; far jump reloads CS
.reload_cs:
    mov cx, 0x10
    mov ds, cx
    mov es, cx
    mov fs, cx
    mov gs, cx
    mov ss, cx

    mov esp, kernel_stack + KERNEL_STACK_SIZE ; stack grows down: point at the top
    call kmain                  ; hand over to C
.loop:
    cli
    hlt
    jmp .loop
