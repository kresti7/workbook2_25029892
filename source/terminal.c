#include "terminal.h"
#include "framebuffer.h"
#include "input.h"
#include "hardware_interrupt_enabler.h"
#include "kstring.h"

#define PROMPT "myos> "
#define OS_VERSION "myos 0.2 (UFCFWK-15-2 Tiny OS)"

int sum_of_three(int a, int b, int c);   /* source/ckernel.c */

struct command {
    const char *name;
    const char *help;
    void (*function)(char *args);
};

static void cmd_help(char *args);
static void cmd_echo(char *args);
static void cmd_clear(char *args);
static void cmd_version(char *args);
static void cmd_shutdown(char *args);
static void cmd_sum(char *args);
static void cmd_colour(char *args);
static void cmd_demo(char *args);

static const struct command commands[] = {
    { "help",     "show this list of commands",              cmd_help     },
    { "echo",     "echo [text]      print the text",         cmd_echo     },
    { "clear",    "clear the screen",                        cmd_clear    },
    { "version",  "show the OS version",                     cmd_version  },
    { "sum",      "sum a b c        add three integers (C from worksheet 2.1)", cmd_sum },
    { "colour",   "colour fg bg     set text colours 0-15",  cmd_colour   },
    { "demo",     "framebuffer colour/cursor demo",          cmd_demo     },
    { "shutdown", "halt the machine safely",                 cmd_shutdown },
};
#define NUM_COMMANDS (sizeof(commands) / sizeof(commands[0]))

/* Return the next space-separated token of *s (null-terminated in place) and
 * advance *s past it. Returns 0 if there are no more tokens. */
static char *next_token(char **s)
{
    char *p = *s, *tok;
    while (*p == ' ') p++;
    if (*p == '\0') { *s = p; return 0; }
    tok = p;
    while (*p && *p != ' ') p++;
    if (*p) *p++ = '\0';
    *s = p;
    return tok;
}

static void cmd_help(char *args)
{
    (void)args;
    fb_print("Available commands:\n");
    for (unsigned int i = 0; i < NUM_COMMANDS; i++) {
        fb_print("  ");
        fb_print(commands[i].name);
        fb_print(" - ");
        fb_print(commands[i].help);
        fb_putc('\n');
    }
}

static void cmd_echo(char *args)
{
    fb_print(args);
    fb_putc('\n');
}

static void cmd_clear(char *args)
{
    (void)args;
    fb_clear();
}

static void cmd_version(char *args)
{
    (void)args;
    fb_print(OS_VERSION);
    fb_putc('\n');
}

static void cmd_shutdown(char *args)
{
    (void)args;
    fb_print("Shutting down... it is now safe to power off.\n");
    disable_hardware_interrupts();
    for (;;) {
        __asm__ volatile ("hlt");
    }
}

static void cmd_sum(char *args)
{
    char *a = next_token(&args);
    char *b = next_token(&args);
    char *c = next_token(&args);

    if (!c || !k_is_number(a) || !k_is_number(b) || !k_is_number(c)) {
        fb_print("usage: sum a b c   (three integers)\n");
        return;
    }
    fb_print_int(sum_of_three(k_atoi(a), k_atoi(b), k_atoi(c)));
    fb_putc('\n');
}

static void cmd_colour(char *args)
{
    char *fg = next_token(&args);
    char *bg = next_token(&args);

    if (!bg || !k_is_number(fg) || !k_is_number(bg)) {
        fb_print("usage: colour fg bg   (numbers 0-15)\n");
        return;
    }
    int f = k_atoi(fg), b = k_atoi(bg);
    if (f < 0 || f > 15 || b < 0 || b > 15) {
        fb_print("colours must be between 0 and 15\n");
        return;
    }
    fb_set_colour((unsigned char)f, (unsigned char)b);
    fb_print("colour set\n");
}

static void cmd_demo(char *args)
{
    (void)args;
    fb_set_colour(FB_LIGHT_CYAN, FB_BLACK);
    fb_print("Colour bars:\n");
    for (int bg = 0; bg < 8; bg++) {
        fb_set_colour(FB_WHITE, (unsigned char)bg);
        fb_print("   ");
    }
    fb_set_colour(FB_LIGHT_GREY, FB_BLACK);
    fb_print("\nhex: ");
    fb_print_hex(0xCAFEBABE);
    fb_putc('\n');
}

void terminal_execute(char *line)
{
    char *p = line;
    char *name, *args;

    while (*p == ' ') p++;
    if (*p == '\0') {
        return;                         /* empty input: just show a new prompt */
    }

    name = p;
    while (*p && *p != ' ') p++;        /* first word is the command */
    if (*p) {
        *p++ = '\0';
        while (*p == ' ') p++;          /* skip spaces before the arguments */
    }
    args = p;                           /* rest of the line (may be empty) */

    for (unsigned int i = 0; i < NUM_COMMANDS; i++) {
        if (k_strcmp(name, commands[i].name) == 0) {
            commands[i].function(args);
            return;
        }
    }

    fb_print("unknown command: ");
    fb_print(name);
    fb_print("  (type 'help')\n");
}

void terminal_run(void)
{
    char line[INPUT_LINE_MAX];

    fb_print("Type 'help' for a list of commands.\n\n");
    for (;;) {
        fb_print(PROMPT);
        readline(line, sizeof(line));   /* the keyboard handler echoes as you type */
        terminal_execute(line);
    }
}
