#include "kstring.h"

unsigned int k_strlen(const char *s)
{
    unsigned int n = 0;
    while (s[n]) n++;
    return n;
}

int k_strcmp(const char *a, const char *b)
{
    while (*a && *a == *b) { a++; b++; }
    return (unsigned char)*a - (unsigned char)*b;
}

int k_is_number(const char *s)
{
    if (*s == '-') s++;
    if (*s == '\0') return 0;
    while (*s) {
        if (*s < '0' || *s > '9') return 0;
        s++;
    }
    return 1;
}

int k_atoi(const char *s)
{
    int sign = 1, n = 0;
    if (*s == '-') { sign = -1; s++; }
    while (*s >= '0' && *s <= '9') { n = n * 10 + (*s - '0'); s++; }
    return sign * n;
}
