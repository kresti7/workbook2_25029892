#include "framebuffer.h"
#include "interrupts.h"
#include "hardware_interrupt_enabler.h"
#include "terminal.h"

void kmain(void)
{
    fb_clear();
    fb_set_colour(FB_LIGHT_GREEN, FB_BLACK);
    fb_print("Tiny OS booted!\n");
    fb_set_colour(FB_LIGHT_GREY, FB_BLACK);

    interrupts_install_idt();          /* IDT + remap/mask the PIC */
    enable_hardware_interrupts();      /* sti: start receiving keyboard IRQs */

    terminal_run();                    /* never returns */
}
