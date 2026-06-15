/**
 * 帧格式 (6 bytes):
 *   [0] 0xAA        帧头
 *   [1] cmd         0x01=NOTE_ON, 0x02=NOTE_OFF
 *   [2] note_num    音符编号（见 music.h 映射表）
 *   [3] reserved    duration(未使用)
 *   [4] amp_255     力度 0‑255 → 0.0‑1.0（仅 NOTE_ON 有效）
 *   [5] checksum    bytes[0]^[1]^[2]^[3]^[4]
 */
#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>

#define PROTO_CMD_NOTE_ON   0x01u
#define PROTO_CMD_NOTE_OFF  0x02u

typedef struct {
    uint8_t cmd;
    uint8_t note_num;
    uint8_t amp_255;
} PianoCmd;

/** 由 USART RX 中断逐字节调用 */
void Protocol_FeedByte(uint8_t byte);

/** 主循环查询：队列中是否有待处理命令 */
uint8_t Protocol_HasCmd(void);

/** 弹出一条命令（无命令时返回 cmd=0） */
PianoCmd Protocol_PopCmd(void);

/** 主循环调用：弹出所有排队命令并驱动电机发声 */
void Protocol_Service(void);

#endif
