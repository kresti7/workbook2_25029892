# Tiny OS - UFCFWK-15-2 Worksheet 2

A very small 32-bit x86 operating system built by following The Little Book of OS Development. It boots with GRUB, runs a kernel written in assembler and C, draws text through a framebuffer driver, and takes keyboard input through interrupts, ending in a small terminal.

## Build and run

```
make            # builds os.iso (needs /opt/os/stage2_eltorito)
make run        # qemu in curses mode; quit with: telnet localhost 45454 -> quit
make run-log    # headless, writes logQ.txt (Ctrl-C to stop)
make clean
```

`make` needs `stage2_eltorito` from `/opt/os/` on the server, so it is not stored in the repo. The build products (`kernel.elf`, `os.iso`, the log) are not committed either, since `make` recreates them.

## Repository layout

```
Makefile      builds the kernel and the ISO, and runs qemu
source/       the kernel: loader, kmain, interrupts, input buffer, terminal
drivers/      hardware drivers, such as the framebuffer
iso/boot/     GRUB configuration used to build the ISO
README.md     this file
```

---

# Part 1: Starting a Tiny OS

## Task 1: Booting from scratch

The first kernel does one thing: it writes `0xCAFEBABE` into `eax`. It is written in assembler because at this point there is no C stack and no library, so C can't run yet.

GRUB only boots a file that has a multiboot header, so the loader starts with one:

```
MAGIC_NUMBER equ 0x1BADB002
FLAGS        equ 0x0
CHECKSUM     equ -MAGIC_NUMBER
```

The magic number is how GRUB recognises a multiboot kernel. I don't need any flags, so that is 0. The checksum is chosen so that magic number + flags + checksum add up to zero, which GRUB uses to check the header is valid.

The linker script puts the kernel at 1 MB:

```
. = 0x00100000;
```

GRUB loads the kernel there because the memory below 1 MB is used by the BIOS and for memory-mapped hardware, so it can't be used for the kernel.

The build goes in these steps: `nasm` assembles the loader, `ld` links it into `kernel.elf`, the ELF file is copied into the `iso/` folder next to GRUB's `stage2_eltorito` and `menu.lst`, `genisoimage` makes `os.iso`, and `qemu` boots the ISO.

To check it worked I ran `make run-log` and looked at the register dump in `logQ.txt`. `eax` is set first thing in `loader`, so the log shows `EAX=CAFEBABE`.

[logQ.txt showing EAX=CAFEBABE]<img width="595" height="197" alt="Screenshot 2026-12-02 234534" src="https://github.com/user-attachments/assets/2567ff02-6f25-474d-8344-00b5a3e9cc24" />


## Task 2: Calling C from assembler

Before C code can run, the loader has to set up a stack. C needs one for its local variables and for function calls, so the stack pointer is set before anything else is called:

```
mov esp, kernel_stack + KERNEL_STACK_SIZE
call kmain
```

The stack grows downwards, which is why `esp` points at the end of the reserved area.

C functions are called with the cdecl convention. The arguments are pushed onto the stack from right to left, the function is called, the return value comes back in `eax`, and the caller removes the arguments afterwards.

```
int sum_of_three(int a, int b, int c) { return a + b + c; }
```

I also wrote `factorial` and `gcd`. The C code is compiled as freestanding, without the standard library or the usual startup files, since there is no operating system underneath yet.

In the terminal the `sum` command calls `sum_of_three`, which is what the screenshot shows.

[sum command calling C]<img width="468" height="125" alt="Screenshot 2026-12-02 233326" src="https://github.com/user-attachments/assets/2d73a9f7-ccca-4051-86ac-aa56610808e7" />


## Task 3: Framebuffer driver

The text screen is memory-mapped at `0xB8000`. Writing to that memory changes what is on screen. The screen is 80 columns by 25 rows, and each cell is 16 bits: one byte for the character and one for the colours, built as `(bg << 4) | fg`.

The blinking cursor is separate from the cell memory and is moved through two I/O ports. I send a command byte to the command port saying which half of the position I am about to give, then write that half to the data port:

```
static void update_cursor(void) {
    unsigned short pos = cur_y * FB_COLS + cur_x;
    outb(FB_COMMAND_PORT, FB_HIGH_BYTE_COMMAND);
    outb(FB_DATA_PORT, (pos >> 8) & 0xFF);
    outb(FB_COMMAND_PORT, FB_LOW_BYTE_COMMAND);
    outb(FB_DATA_PORT, pos & 0xFF);
}
```

C can't write to I/O ports directly, so `outb` is a small assembler function.

The functions that make up the 2D API:

| Function                                          | Purpose                                               |
| ------------------------------------------------- | ----------------------------------------------------- |
| `fb_clear()`                                      | clear the screen, cursor to (0,0)                     |
| `fb_move(x, y)`                                   | move the cursor (clamped to 80x25)                    |
| `fb_set_colour(fg, bg)`                           | set text colour                                       |
| `fb_putc(c)` / `fb_write_char(c)` / `fb_print(s)` | print a character / string (\n, \r, \t, wrap, scroll) |
| `fb_print_int/uint/hex(n)`                        | print numbers                                         |
| `fb_newline()` / `fb_backspace()`                 | used by the keyboard handler                          |

I ran it with qemu in curses mode, which draws the text screen inside the terminal. To quit that, I connect with `telnet localhost 45454` and type `quit`.

![framebuffer text, colours and numbers]<img width="259" height="148" alt="Screenshot 2026-12-02 234932" src="https://github.com/user-attachments/assets/4eade725-e5f2-42ee-a97e-8de3c23cc4b8" />

---

# Part 2: Inputs and Interrupts

## Task 1: Displaying keyboard input

When a key is pressed, the keyboard controller signals the PIC on IRQ 1, and the PIC interrupts the CPU. The CPU looks up vector 33 in the IDT and jumps to `interrupt_handler_33`. That assembler stub jumps to `common_interrupt_handler`, which saves the registers and calls the C function `interrupt_handler`.

Each IDT entry is filled in like this:

```
idt_descriptors[index].type_and_attr = (0x01 << 7) | 0xE;  // present, ring 0, 32-bit interrupt gate
```

The PIC has to be remapped to `0x20` for IRQs 0 to 7 and `0x28` for IRQs 8 to 15. By default IRQs 0 to 7 use vectors 0 to 7, and those collide with CPU exceptions (which use 0 to 31), so a timer tick could look like a double fault. After remapping, the keyboard IRQ 1 arrives as vector 33.

I only unmask IRQ 1. If another IRQ fired with no handler in the IDT, the CPU would fault and eventually triple-fault and reset.

After the handler runs, `pic_acknowledge` has to tell the PIC the interrupt is finished. Without it the PIC won't send any more interrupts, so the keyboard would work for one key press and then stop.

In the handler, the scan code read from the keyboard is converted to ASCII, then handled like this:

```
if (ascii == '\b')      { if (line_len > 0 && input_push('\b')) { line_len--; fb_backspace(); } }
else if (ascii == '\n') { if (input_push('\n')) { line_len = 0; fb_newline(); } }
else                    { /* push and fb_write_char */ }
```

The keyboard sends scan codes (set 1), not ASCII. Bit 7 is set when a key is released, so releases are ignored. Extended keys send a `0xE0` prefix, which I skip. Backspace only removes characters on the current line, so it never erases the prompt.

[typing and backspace]<img width="300" height="121" alt="Screenshot 2026-12-02 235925" src="https://github.com/user-attachments/assets/57e57f0b-430a-47e2-b5b8-59b51721146a" />


## Task 2: Input buffer API (`getc`, `readline`)

The interrupt handler doesn't print straight to the screen as the only thing it does. It also pushes each character into a ring buffer, and the rest of the kernel reads from there with `getc()`.

```
int input_push(u8int c) {
    u32int next = (head + 1) % INPUT_BUFFER_SIZE;
    if (next == tail) return 0;      // full: drop
    buffer[head] = c; head = next; return 1;
}
```

`head` is only written by the interrupt handler and `tail` is only written by `getc`, so no lock is needed. If the buffer is full, new input is dropped. `readline` reads characters with `getc` until Enter, stops adding to the string when it is full so it can't overflow, and always null-terminates.

When the buffer is empty, `getc` waits for the next interrupt:

```
disable_hardware_interrupts();
while (head == tail) wait_for_interrupt();   // sti; hlt; cli
```

The check and the sleep must happen without an interrupt slipping in between, otherwise a key could arrive after the check and before the `hlt`, and the wake-up would be lost. `sti` only takes effect after the next instruction, so `sti; hlt` is safe: the interrupt can only arrive once the CPU is halted. This also means `getc` blocks the CPU instead of spinning in a loop.

[readline in use]<img width="469" height="77" alt="Screenshot 2026-12-03 000318" src="https://github.com/user-attachments/assets/09db50e3-b576-40c2-afcb-97c1d275e0e4" />


## Task 3: Terminal

The terminal prints a prompt, reads a line with `readline`, splits it, and runs the matching command. Commands are kept in a table:

```
struct command { const char *name; const char *help; void (*function)(char *args); };
```

Commands: `help`, `echo`, `clear`, `version`, `sum`, `colour`, `demo`, `shutdown`.

The first word of the line is the command name and the rest is passed on as the argument string. The name is looked up in the table, and the function pointer is called with the arguments. An empty line just shows the prompt again, and an unknown name prints a message saying the command is not known.

What each command does:

| Command    | What it does                                                  |
| ---------- | ------------------------------------------------------------- |
| `help`     | lists the commands, using the `help` text from the table      |
| `echo`     | prints its arguments back to the screen                       |
| `clear`    | clears the screen with `fb_clear()`                           |
| `version`  | prints the version of the OS                                  |
| `sum`      | adds numbers using the C function `sum_of_three`              |
| `colour`   | changes the text colour with `fb_set_colour()`                |
| `demo`     | shows the framebuffer features (colours, numbers) in one go   |
| `shutdown` | stops the machine                                             |

[terminal with several commands]<img width="570" height="224" alt="Screenshot 2026-12-03 000352" src="https://github.com/user-attachments/assets/42048f98-3bbe-49f1-9c65-770afa59e731" />


## Reflection

The most useful thing about this worksheet was seeing how much a normal program takes for granted. With no operating system underneath, nothing sets up a stack, nothing prints, and nothing reads the keyboard, so each of these had to be built before the next could work.

A few things stood out:

- Interrupts are easy to get subtly wrong. The PIC must be acknowledged after every interrupt or the keyboard stops after one key, and an interrupt without an IDT entry ends in a triple fault and a reset.
- The order of fields in the `cpu_state` struct has to match the order the assembler stub pushes the registers, otherwise the C handler reads the wrong values.
- Anything shared between the interrupt handler and normal code needs thought. The ring buffer works without a lock because each side only writes one of `head` and `tail`, and `sti; hlt` avoids losing a wake-up.
- Debugging is harder with no debugger and no `printf`. The qemu register dump in `logQ.txt` and the framebuffer were my main ways to see what was going on.
