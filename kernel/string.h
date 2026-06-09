#pragma once
#include <stddef.h>

void  *memset(void *dst, int val, size_t len);
void  *memcpy(void *dst, const void *src, size_t len);
size_t strlen(const char *str);
int    strcmp(const char *a, const char *b);
char  *strcpy(char *dst, const char *src);
