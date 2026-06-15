#ifndef DRV8313_H
#define DRV8313_H

#include <stdint.h>

void DRV8313_Init(uint32_t pwm_freq_hz);

/** 同时设置三相占空比（0‑1000） */
void DRV8313_SetDutyABC(uint16_t a, uint16_t b, uint16_t c);

#endif
