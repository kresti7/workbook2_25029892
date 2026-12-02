#ifndef INCLUDE_INPUT_H
#define INCLUDE_INPUT_H

#include "type.h"

#define INPUT_BUFFER_SIZE 256   /* ring buffer capacity (one slot is kept free) */
#define INPUT_LINE_MAX    128   /* longest line (incl. terminating 0) the keyboard
                                   handler will accept; use buffers of this size */

/* Called by the keyboard interrupt handler. Returns 1 if stored, 0 if the
 * buffer is full (the character is dropped). */
int  input_push(u8int c);

/* Number of characters waiting in the buffer. */
u32int input_available(void);

/* Remove and return one character. Blocks (halting the CPU) while the buffer
 * is empty. Interrupts are enabled when it returns. */
char getc(void);

/* Read characters with getc() until Enter. Stores at most size-1 characters in
 * buf, always null-terminated; the newline is not stored. Backspace removes the
 * last stored character. Returns the length, or -1 if buf is NULL/size is 0. */
int  readline(char *buf, u32int size);

#endif /* INCLUDE_INPUT_H */
