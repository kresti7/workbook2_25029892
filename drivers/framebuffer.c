#include "framebuffer.h"
#include "io.h"

#define FB_ADDRESS   0x000B8000
#define FB_COLS      80
#define FB_ROWS      25
#define FB_COMMAND_PORT      0x3D4
#define FB_DATA_PORT         0x3D5
#define FB_HIGH_BYTE_COMMAND 14
#define FB_LOW_BYTE_COMMAND  15

static volatile unsigned short *fb = (volatile unsigned short *)FB_ADDRESS;
static unsigned short cur_x = 0, cur_y = 0;
static unsigned char  attr = (FB_BLACK << 4) | FB_LIGHT_GREY;

static void update_cursor(void) {
    unsigned short pos = cur_y * FB_COLS + cur_x;
    outb(FB_COMMAND_PORT, FB_HIGH_BYTE_COMMAND);
    outb(FB_DATA_PORT, (pos >> 8) & 0xFF);
    outb(FB_COMMAND_PORT, FB_LOW_BYTE_COMMAND);
    outb(FB_DATA_PORT, pos & 0xFF);
}

static void scroll(void) {
    for (int i = 0; i < FB_COLS * (FB_ROWS - 1); i++)
        fb[i] = fb[i + FB_COLS];
    for (int i = FB_COLS * (FB_ROWS - 1); i < FB_COLS * FB_ROWS; i++)
        fb[i] = ((unsigned short)attr << 8) | ' ';
    cur_y = FB_ROWS - 1;
}

void fb_set_colour(unsigned char fg, unsigned char bg) {
    attr = ((bg & 0x0F) << 4) | (fg & 0x0F);
}

void fb_clear(void) {
    for (int i = 0; i < FB_COLS * FB_ROWS; i++)
        fb[i] = ((unsigned short)attr << 8) | ' ';
    cur_x = cur_y = 0;
    update_cursor();
}

void fb_move(unsigned short x, unsigned short y) {
    if (x >= FB_COLS) x = FB_COLS - 1;
    if (y >= FB_ROWS) y = FB_ROWS - 1;
    cur_x = x; cur_y = y;
    update_cursor();
}

static void putc_nocursor(char c) {
    if (c == '\n')      { cur_x = 0; cur_y++; }
    else if (c == '\r') { cur_x = 0; }
    else if (c == '\t') { cur_x = (cur_x + 4) & ~3; }
    else {
        fb[cur_y * FB_COLS + cur_x] = ((unsigned short)attr << 8) | (unsigned char)c;
        cur_x++;
    }
    if (cur_x >= FB_COLS) { cur_x = 0; cur_y++; }
    if (cur_y >= FB_ROWS) scroll();
}

void fb_putc(char c) { putc_nocursor(c); update_cursor(); }

void fb_print(const char *s) {
    while (*s) putc_nocursor(*s++);
    update_cursor();
}

void fb_print_uint(unsigned int n) {
    char buf[11]; int i = 0;
    if (n == 0) buf[i++] = '0';
    while (n > 0) { buf[i++] = '0' + (n % 10); n /= 10; }
    while (i > 0) putc_nocursor(buf[--i]);
    update_cursor();
}

void fb_print_int(int n) {
    unsigned int u = (unsigned int)n;
    if (n < 0) { putc_nocursor('-'); u = -u; }
    fb_print_uint(u);
}

void fb_print_hex(unsigned int n) {
    const char *digits = "0123456789ABCDEF";
    putc_nocursor('0'); putc_nocursor('x');
    for (int shift = 28; shift >= 0; shift -= 4)
        putc_nocursor(digits[(n >> shift) & 0xF]);
    update_cursor();
}

/* --- additions for Worksheet 2 Part 2 (keyboard echo) --- */

void fb_write_char(char c) { fb_putc(c); }

void fb_newline(void) { fb_putc('\n'); }

void fb_backspace(void) {
    if (cur_x > 0) {
        cur_x--;
    } else if (cur_y > 0) {
        cur_y--;
        cur_x = FB_COLS - 1;
    }
    fb[cur_y * FB_COLS + cur_x] = ((unsigned short)attr << 8) | ' ';
    update_cursor();
}
