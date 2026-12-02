#ifndef INCLUDE_KSTRING_H
#define INCLUDE_KSTRING_H

/* Tiny freestanding replacements for the C library string functions. */
unsigned int k_strlen(const char *s);
int          k_strcmp(const char *a, const char *b);
int          k_is_number(const char *s);   /* optional '-' then digits only */
int          k_atoi(const char *s);

#endif
