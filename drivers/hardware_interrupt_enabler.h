#ifndef INCLUDE_HARDWARE_INTERRUPT_ENABLER_H
#define INCLUDE_HARDWARE_INTERRUPT_ENABLER_H

void enable_hardware_interrupts(void);
void disable_hardware_interrupts(void);

/* Atomically enable interrupts and halt the CPU until one arrives, then
 * disable interrupts again. Used by getc() to sleep without a lost-wakeup
 * race. Must be called with interrupts disabled. */
void wait_for_interrupt(void);

#endif /* INCLUDE_HARDWARE_INTERRUPT_ENABLER_H */
