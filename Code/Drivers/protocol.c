#include "protocol.h"
#include "music.h"
#include "stm32f10x.h"

#define QUEUE_SIZE  256u
#define QUEUE_MASK  (QUEUE_SIZE - 1u)

static volatile uint16_t q_wr;
static volatile uint16_t q_rd;
static PianoCmd  q_buf[QUEUE_SIZE];

static void queue_push(const PianoCmd *c)
{
    uint16_t next = (q_wr + 1u) & QUEUE_MASK;
    if (next == q_rd) {
        /* 队列满：NOTE_OFF 优先——丢弃最旧的一条腾出空间 */
        if (c->cmd == PROTO_CMD_NOTE_OFF)
            q_rd = (q_rd + 1u) & QUEUE_MASK;
        else
            return;                            /* NOTE_ON 直接丢弃 */
    }
    q_buf[q_wr] = *c;
    q_wr = (q_wr + 1u) & QUEUE_MASK;
}

/* ---------- 帧解析状态机 ---------- */

#define FRAME_HEAD  0xAAu

enum { S_IDLE, S_CMD, S_NOTE, S_DUR, S_AMP, S_CHK };

static uint8_t s_state;
static uint8_t s_cmd, s_note, s_dur, s_amp;

void Protocol_FeedByte(uint8_t byte)
{
    switch (s_state) {
    case S_IDLE:
        if (byte == FRAME_HEAD) s_state = S_CMD;
        break;
    case S_CMD:   s_cmd  = byte; s_state = S_NOTE; break;
    case S_NOTE:  s_note = byte; s_state = S_DUR;  break;
    case S_DUR:   s_dur  = byte; s_state = S_AMP;  break;
    case S_AMP:   s_amp  = byte; s_state = S_CHK;  break;
    case S_CHK: {
        uint8_t chk = FRAME_HEAD ^ s_cmd ^ s_note ^ s_dur ^ s_amp;
        if (byte == chk &&
            (s_cmd == PROTO_CMD_NOTE_ON || s_cmd == PROTO_CMD_NOTE_OFF))
        {
            PianoCmd c = { .cmd = s_cmd, .note_num = s_note, .amp_255 = s_amp };
            queue_push(&c);
        }
        s_state = S_IDLE;
        break;
    }
    default:
        s_state = S_IDLE;
        break;
    }
}

/* ---------- 主循环接口 ---------- */

uint8_t Protocol_HasCmd(void)
{
    return q_rd != q_wr;
}

PianoCmd Protocol_PopCmd(void)
{
    PianoCmd c = { 0 };
    __disable_irq();
    if (q_rd != q_wr) {
        c = q_buf[q_rd];
        q_rd = (q_rd + 1u) & QUEUE_MASK;
    }
    __enable_irq();
    return c;
}

void Protocol_Service(void)
{
    PianoCmd c;
    while ((c = Protocol_PopCmd()).cmd != 0u) {
        if (c.cmd == PROTO_CMD_NOTE_ON) {
            float amp = (float)c.amp_255 / 255.0f;
            Music_NoteOn(c.note_num, amp);
        } else {
            Music_NoteOff();
        }
    }
}
