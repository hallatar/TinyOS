#include "string.h"

void *memset(void *dst, int val, size_t len) {
    unsigned char *p = dst;
    while (len--) *p++ = (unsigned char)val;
    return dst;
}

void *memcpy(void *dst, const void *src, size_t len) {
    unsigned char *d = dst;
    const unsigned char *s = src;
    while (len--) *d++ = *s++;
    return dst;
}

size_t strlen(const char *str) {
    size_t n = 0;
    while (*str++) n++;
    return n;
}

int strcmp(const char *a, const char *b) {
    while (*a && (*a == *b)) { a++; b++; }
    return (unsigned char)*a - (unsigned char)*b;
}

char *strcpy(char *dst, const char *src) {
    char *d = dst;
    while ((*d++ = *src++));
    return dst;
}
