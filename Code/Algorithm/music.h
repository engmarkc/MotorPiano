/**
 * 音符编号规则:
 *   C3 八度: 1‑7  (Do Re Mi Fa Sol La Si)
 *   C4 八度: 11‑17
 *   C5 八度: 21‑27
 *   0 = 休止符
 */
#ifndef MUSIC_H
#define MUSIC_H

#include <stdint.h>

/** 音符编号 → 频率 (Hz)，无效返回 0 */
float    Music_NoteToHz(uint8_t note_num);

/** 开始发声（设置 SPWM 频率与幅度） */
void     Music_NoteOn(uint8_t note_num, float amplitude);

/** 停止发声 */
void     Music_NoteOff(void);

/** 阻塞播放单个音符 */
void     Music_PlayNote(uint8_t note_num, uint32_t duration_ms, float amplitude);

/** 阻塞播放旋律数组 */
void     Music_PlayMelody(const uint8_t *melody, uint32_t len,
                          uint32_t note_ms, float amplitude);

#endif
