#pragma once

void keyboard_init(void);

/* Returns the last character typed, or 0 if none pending */
char keyboard_getchar(void);
