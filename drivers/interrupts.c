#include "interrupts.h"
#include "pic.h"
#include "io.h"
#include "framebuffer.h"
#include "keyboard.h"
#include "input.h"

#define INTERRUPTS_DESCRIPTOR_COUNT 256
#define INTERRUPTS_KEYBOARD         33

#define KEYBOARD_STATUS_PORT 0x64
#define KEYBOARD_EXTENDED    0xE0   /* prefix byte for arrows, etc. */

struct IDTDescriptor idt_descriptors[INTERRUPTS_DESCRIPTOR_COUNT];
struct IDT idt;

/* Number of characters on the line currently being typed. Used so that
 * Backspace never erases the prompt and a line cannot overflow readline(). */
static u32int line_len = 0;
static u8int  extended = 0;   /* previous byte was the 0xE0 prefix */

void interrupts_init_descriptor(s32int index, u32int address)
{
    idt_descriptors[index].offset_high = (address >> 16) & 0xFFFF; /* bits 16..31 */
    idt_descriptors[index].offset_low  = (address & 0xFFFF);       /* bits 0..15  */
    idt_descriptors[index].segment_selector = 0x08; /* kernel code segment (our GDT, see loader.asm) */
    idt_descriptors[index].reserved = 0x00;

    /*
     * Bit:     | 31      16 | 15 | 14 13 | 12 | 11 10 9 8 | 7 6 5 | 4 3 2 1 0 |
     * Content: | offset high| P  | DPL   | S  | D and Type| 0 0 0 | reserved  |
     * P = present, DPL = privilege level, S = 0 for gates,
     * D/Type = 0b1110 -> 32-bit interrupt gate (interrupts disabled on entry)
     */
    idt_descriptors[index].type_and_attr = (0x01 << 7) | /* P */
                                           (0x00 << 6) | (0x00 << 5) | /* DPL 0 */
                                           0xE;          /* 32-bit interrupt gate */
}

void interrupts_install_idt(void)
{
    interrupts_init_descriptor(INTERRUPTS_KEYBOARD, (u32int)interrupt_handler_33);

    idt.address = (u32int)&idt_descriptors;
    idt.size    = sizeof(struct IDTDescriptor) * INTERRUPTS_DESCRIPTOR_COUNT - 1;
    load_idt((u32int)&idt);

    pic_remap(PIC_1_OFFSET, PIC_2_OFFSET);

    /* Only the keyboard (IRQ1) has a handler. Any other unmasked IRQ (e.g. the
     * timer on IRQ0) would hit an empty IDT entry and triple-fault the machine,
     * so mask everything except IRQ1. 1 = masked. */
    outb(PIC_1_DATA, 0xFD);   /* 1111 1101: only IRQ1 enabled */
    outb(PIC_2_DATA, 0xFF);   /* all slave IRQs masked */
}

/* Interrupt handlers ********************************************************/

void interrupt_handler(__attribute__((unused)) struct cpu_state cpu,
                       u32int interrupt,
                       __attribute__((unused)) struct stack_state stack)
{
    u8int input;
    u8int ascii;

    switch (interrupt) {
    case INTERRUPTS_KEYBOARD:
        while (inb(KEYBOARD_STATUS_PORT) & 1) {          /* output buffer full */
            input = keyboard_read_scan_code();

            if (input == KEYBOARD_EXTENDED) { extended = 1; continue; }
            if (extended)                   { extended = 0; continue; } /* ignore arrows etc. */
            if (input & 0x80)               { continue; }               /* key release */
            if (input > KEYBOARD_MAX_ASCII) { continue; }

            ascii = keyboard_scan_code_to_ascii(input);
            if (ascii == 0) { continue; }

            if (ascii == '\b') {
                /* Remove the last character (only if there is one on this line) */
                if (line_len > 0 && input_push('\b')) {
                    line_len--;
                    fb_backspace();
                }
            } else if (ascii == '\n') {
                /* Move to a new line and hand the newline to the reader */
                if (input_push('\n')) {
                    line_len = 0;
                    fb_newline();
                }
            } else {
                /* Regular character: buffer it and show it */
                if (line_len < INPUT_LINE_MAX - 1 && input_push(ascii)) {
                    line_len++;
                    fb_write_char(ascii);
                }
            }
        }
        pic_acknowledge(interrupt);   /* without this no further IRQs arrive */
        break;

    default:
        break;
    }
}
