#ifndef MP6540_H
#define MP6540_H

#include <stdint.h>

void MP6540_Init(uint32_t pwm_freq_hz);
void MP6540_SetEnable(uint8_t ena, uint8_t enb, uint8_t enc, uint8_t nsleep);
void MP6540_SetDutyA(uint16_t duty_0_1000);
void MP6540_SetDutyB(uint16_t duty_0_1000);
void MP6540_SetDutyC(uint16_t duty_0_1000);
void MP6540_SetDutyABC(uint16_t a, uint16_t b, uint16_t c);
uint8_t MP6540_ReadFault(void);

#endif
