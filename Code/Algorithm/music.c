#include "music.h"
#include "spwm.h"
#include "delay.h"

/* ---- 频率表 (Hz) ---- */

/*  C 大调三个八度，索引 = 音符编号 */
static const float NOTE_HZ[] = {
    /*  0 */ 0.0f,
    /*  1 */ 130.81f, /* C3  */
    /*  2 */ 146.83f, /* D3  */
    /*  3 */ 164.81f, /* E3  */
    /*  4 */ 174.61f, /* F3  */
    /*  5 */ 196.00f, /* G3  */
    /*  6 */ 220.00f, /* A3  */
    /*  7 */ 246.94f, /* B3  */
    /*  8 */ 0, /*  9 */ 0, /* 10 */ 0,
    /* 11 */ 261.63f, /* C4  */
    /* 12 */ 293.66f, /* D4  */
    /* 13 */ 329.63f, /* E4  */
    /* 14 */ 349.23f, /* F4  */
    /* 15 */ 392.00f, /* G4  */
    /* 16 */ 440.00f, /* A4  */
    /* 17 */ 493.88f, /* B4  */
    /* 18 */ 0, /* 19 */ 0, /* 20 */ 0,
    /* 21 */ 523.25f, /* C5  */
    /* 22 */ 587.33f, /* D5  */
    /* 23 */ 659.25f, /* E5  */
    /* 24 */ 698.46f, /* F5  */
    /* 25 */ 783.99f, /* G5  */
    /* 26 */ 880.00f, /* A5  */
    /* 27 */ 987.77f, /* B5  */
};

#define NOTE_MAX  (sizeof(NOTE_HZ) / sizeof(NOTE_HZ[0]) - 1u)

/* ---- 接口实现 ---- */

float Music_NoteToHz(uint8_t note_num)
{
    if (note_num > NOTE_MAX) return 0.0f;
    return NOTE_HZ[note_num];
}

void Music_NoteOn(uint8_t note_num, float amplitude)
{
    float hz = Music_NoteToHz(note_num);
    if (hz <= 0.0f || amplitude <= 0.0f) {
        Music_NoteOff();
        return;
    }
    SPWM_SetElecHz(hz);
    SPWM_SetAmplitude(amplitude);
}

void Music_NoteOff(void)
{
    SPWM_SetAmplitude(0.0f);
    SPWM_SetElecHz(0.0f);
}

void Music_PlayNote(uint8_t note_num, uint32_t duration_ms, float amplitude)
{
    float hz = Music_NoteToHz(note_num);
    if (hz <= 0.0f) {
        SPWM_SetElecHz(0.0f);
        Delay_ms(duration_ms);
        return;
    }
    SPWM_SetElecHz(hz);
    SPWM_SetAmplitude(amplitude);
    Delay_ms(duration_ms);
    SPWM_SetAmplitude(0.0f);
}

void Music_PlayMelody(const uint8_t *melody, uint32_t len,
                      uint32_t note_ms, float amplitude)
{
    for (uint32_t i = 0; i < len; i++)
        Music_PlayNote(melody[i], note_ms, amplitude);
}
