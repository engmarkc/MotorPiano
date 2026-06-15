#ifndef SPWM_H
#define SPWM_H

#include <stdint.h>

/**
 * @param update_us  TIM2 中断周期 (µs)，如 100 → 10 kHz
 * @param elec_hz    初始电角频率 (Hz)
 * @param amplitude  初始调制度 (0‑1)
 */
void SPWM_Init(uint32_t update_us, float elec_hz, float amplitude);

void SPWM_SetElecHz(float hz);
void SPWM_SetAmplitude(float amp);

/** 由 TIM2 更新中断调用 */
void SPWM_Update(void);

#endif /* SPWM_H */
