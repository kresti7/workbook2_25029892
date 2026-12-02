# Tiny OS – UFCFWK-15-2 Worksheet 2

> TODO: replace every *italic TODO* with your own explanation and screenshots.
> Do not paste whole files; short snippets that show understanding are what is wanted.

## Build and run
```
make            # builds os.iso (needs /opt/os/stage2_eltorito)
make run        # qemu in curses mode; quit with: telnet localhost 45454 -> quit
make run-log    # headless, writes logQ.txt (Ctrl-C to stop)
make clean
```

---
# Part 1 – Starting a Tiny OS

## Task 1: Booting from scratch
*TODO: the first kernel only writes 0xCAFEBABE to eax; why it is assembler (no C stack/library).*

```nasm
MAGIC_NUMBER equ 0x1BADB002
FLAGS        equ 0x0
CHECKSUM     equ -MAGIC_NUMBER
```
*TODO: magic number, flags, checksum (sum to 0), why GRUB needs the multiboot header.*

```
. = 0x00100000;
```
*TODO: why 1 MB. Build pipeline nasm -> ld -> iso/ -> genisoimage -> qemu.*

*TODO: screenshot of logQ.txt showing EAX=CAFEBABE (eax is set first thing in `loader`).*

## Task 2: Calling C from assembler
```nasm
mov esp, kernel_stack + KERNEL_STACK_SIZE
call kmain
```
*TODO: why the stack comes first; cdecl (args right to left, result in eax, caller cleans up).*

```c
int sum_of_three(int a, int b, int c) { return a + b + c; }
```
*TODO: factorial and gcd; freestanding compiler flags; screenshot (the `sum` command in the terminal calls sum_of_three).*

## Task 3: Framebuffer driver
*TODO: memory-mapped I/O at 0xB8000, 16-bit cell = character + attribute (bg<<4 | fg).*

```c
static void update_cursor(void) {
    unsigned short pos = cur_y * FB_COLS + cur_x;
    outb(FB_COMMAND_PORT, FB_HIGH_BYTE_COMMAND);
    outb(FB_DATA_PORT, (pos >> 8) & 0xFF);
    outb(FB_COMMAND_PORT, FB_LOW_BYTE_COMMAND);
    outb(FB_DATA_PORT, pos & 0xFF);
}
```
| Function | Purpose |
|---|---|
| `fb_clear()` | clear the screen, cursor to (0,0) |
| `fb_move(x, y)` | move the cursor (clamped to 80x25) |
| `fb_set_colour(fg, bg)` | set text colour |
| `fb_putc(c)` / `fb_write_char(c)` / `fb_print(s)` | print a character / string (\n, \r, \t, wrap, scroll) |
| `fb_print_int/uint/hex(n)` | print numbers |
| `fb_newline()` / `fb_backspace()` | used by the keyboard handler |

*TODO: curses mode + telnet quit; screenshot.*

---
# Part 2 – Inputs & Interrupts

## Task 1: Displaying keyboard input
*TODO: explain the chain: key press -> keyboard controller -> PIC (IRQ1) -> CPU looks up vector 33 in the IDT -> `interrupt_handler_33` -> `common_interrupt_handler` -> C `interrupt_handler`.*

IDT entry (interrupts.c):
```c
idt_descriptors[index].type_and_attr = (0x01 << 7) | 0xE;  // present, ring 0, 32-bit interrupt gate
```
*TODO: why the PIC is remapped to 0x20/0x28 (IRQs 0-7 collide with CPU exceptions 0-31); why only IRQ1 is unmasked (an unhandled IRQ would triple-fault); why `pic_acknowledge` is required.*

```c
if (ascii == '\b')      { if (line_len > 0 && input_push('\b')) { line_len--; fb_backspace(); } }
else if (ascii == '\n') { if (input_push('\n')) { line_len = 0; fb_newline(); } }
else                    { /* push and fb_write_char */ }
```
*TODO: scan codes vs ASCII (set 1, bit 7 = key release), 0xE0 prefix for extended keys is skipped, backspace never erases the prompt.*

*TODO: screenshot of typing and backspace.*

## Task 2: Input buffer API (`getc`, `readline`)
```c
int input_push(u8int c) {
    u32int next = (head + 1) % INPUT_BUFFER_SIZE;
    if (next == tail) return 0;      // full: drop
    buffer[head] = c; head = next; return 1;
}
```
*TODO: ring buffer (head written only by the interrupt handler, tail only by getc, so no lock needed); full buffer drops input; `readline` truncates safely and null-terminates.*

```c
disable_hardware_interrupts();
while (head == tail) wait_for_interrupt();   // sti; hlt; cli
```
*TODO: why check-then-sleep must be atomic (sti takes effect after the next instruction, so no lost wake-up); getc blocks instead of spinning.*

## Task 3: Terminal
```c
struct command { const char *name; const char *help; void (*function)(char *args); };
```
Commands: `help`, `echo`, `clear`, `version`, `sum`, `colour`, `demo`, `shutdown`.

*TODO: parsing steps (first word = command, rest = args, table lookup, unknown command message, blank input); screenshots of several commands.*

## Reflection
*TODO: problems you hit (e.g. IRQ not acknowledged, triple faults, struct order of cpu_state vs push order) and how you fixed them.*
