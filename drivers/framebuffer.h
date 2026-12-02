#ifndef FRAMEBUFFER_H
#define FRAMEBUFFER_H

enum fb_colour {
    FB_BLACK, FB_BLUE, FB_GREEN, FB_CYAN, FB_RED, FB_MAGENTA, FB_BROWN, FB_LIGHT_GREY,
    FB_DARK_GREY, FB_LIGHT_BLUE, FB_LIGHT_GREEN, FB_LIGHT_CYAN, FB_LIGHT_RED,
    FB_LIGHT_MAGENTA, FB_LIGHT_BROWN, FB_WHITE
};

void fb_clear(void);
void fb_move(unsigned short x, unsigned short y);   /* x = column, y = row */
void fb_set_colour(unsigned char fg, unsigned char bg);
void fb_putc(char c);
void fb_print(const char *s);
void fb_print_uint(unsigned int n);
void fb_print_int(int n);
void fb_print_hex(unsigned int n);
void fb_write_char(char c);   /* same as fb_putc */
void fb_newline(void);
void fb_backspace(void);      /* move back one cell and erase it */

#endif
