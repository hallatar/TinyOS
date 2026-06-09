#pragma once
#include <stdint.h>

void timer_init(uint32_t hz);
uint32_t timer_ticks(void);
void timer_wait(uint32_t ticks);
