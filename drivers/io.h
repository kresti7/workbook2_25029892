#ifndef INCLUDE_IO_H
#define INCLUDE_IO_H

/* Implemented in source/io.s */

/** outb: send a byte to an I/O port */
void outb(unsigned short port, unsigned char data);

/** inb: read a byte from an I/O port */
unsigned char inb(unsigned short port);

#endif /* INCLUDE_IO_H */
