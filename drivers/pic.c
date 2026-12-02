#include "pic.h"
#include "io.h"

/* Writing to port 0x80 takes about 1us: gives old PICs time to settle. */
static void io_wait(void) { outb(0x80, 0); }

/* Remap the PICs. By default IRQ0-7 collide with CPU exceptions (0-31),
 * so we move them to offset1.. (master) and offset2.. (slave). */
void pic_remap(s32int offset1, s32int offset2)
{
    u8int mask1 = inb(PIC_1_DATA);   /* save current interrupt masks */
    u8int mask2 = inb(PIC_2_DATA);

    outb(PIC_1_COMMAND, PIC_ICW1_INIT | PIC_ICW1_ICW4); io_wait();
    outb(PIC_2_COMMAND, PIC_ICW1_INIT | PIC_ICW1_ICW4); io_wait();

    outb(PIC_1_DATA, (u8int)offset1); io_wait();  /* ICW2: vector offsets */
    outb(PIC_2_DATA, (u8int)offset2); io_wait();

    outb(PIC_1_DATA, 4); io_wait();   /* ICW3: master has a slave on IRQ2 */
    outb(PIC_2_DATA, 2); io_wait();   /* ICW3: slave cascade identity */

    outb(PIC_1_DATA, PIC_ICW4_8086); io_wait();
    outb(PIC_2_DATA, PIC_ICW4_8086); io_wait();

    outb(PIC_1_DATA, mask1);          /* restore saved masks */
    outb(PIC_2_DATA, mask2);
}

/* Tell the PIC(s) we have finished handling an interrupt (EOI). */
void pic_acknowledge(u32int interrupt)
{
    if (interrupt < PIC_1_OFFSET || interrupt > PIC_2_END) {
        return;
    }
    if (interrupt < PIC_2_OFFSET) {
        outb(PIC_1_COMMAND, PIC_ACKNOWLEDGE);
    } else {
        outb(PIC_2_COMMAND, PIC_ACKNOWLEDGE);
        outb(PIC_1_COMMAND, PIC_ACKNOWLEDGE);   /* slave goes via master IRQ2 */
    }
}
