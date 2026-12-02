#ifndef INCLUDE_TERMINAL_H
#define INCLUDE_TERMINAL_H

void terminal_run(void);              /* never returns */
void terminal_execute(char *line);    /* parse and run one command line */

#endif
