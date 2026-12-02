#include "input.h"
#include "hardware_interrupt_enabler.h"

/*
 * Circular (ring) buffer. There is exactly one producer (the keyboard
 * interrupt handler, which only writes `head`) and one consumer (getc, which
 * only writes `tail`), so no lock is needed for the data itself.
 * empty:  head == tail     full: (head + 1) % SIZE == tail
 */
static volatile u8int  buffer[INPUT_BUFFER_SIZE];
static volatile u32int head = 0;   /* next slot to write (ISR)  */
static volatile u32int tail = 0;   /* next slot to read  (getc) */

int input_push(u8int c)
{
    u32int next = (head + 1) % INPUT_BUFFER_SIZE;
    if (next == tail) {
        return 0;                  /* full: drop the character */
    }
    buffer[head] = c;
    head = next;
    return 1;
}

u32int input_available(void)
{
    return (head + INPUT_BUFFER_SIZE - tail) % INPUT_BUFFER_SIZE;
}

char getc(void)
{
    char c;

    /* Check-then-sleep must be atomic, otherwise a key press arriving between
     * the check and hlt would be missed until the next key. */
    disable_hardware_interrupts();
    while (head == tail) {
        wait_for_interrupt();      /* sti; hlt; cli */
    }
    c = (char)buffer[tail];
    tail = (tail + 1) % INPUT_BUFFER_SIZE;
    enable_hardware_interrupts();
    return c;
}

int readline(char *buf, u32int size)
{
    u32int len = 0;
    char c;

    if (buf == 0 || size == 0) {
        return -1;
    }

    for (;;) {
        c = getc();
        if (c == '\n') {
            break;
        }
        if (c == '\b') {
            if (len > 0) { len--; }
            continue;
        }
        if (len < size - 1) {      /* leave room for the terminating 0 */
            buf[len++] = c;
        }                          /* else: line too long, ignore extra input */
    }
    buf[len] = '\0';
    return (int)len;
}
