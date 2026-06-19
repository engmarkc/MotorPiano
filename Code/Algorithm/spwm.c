#include "spwm.h"
// #include "drv8313.h"
#include "mp6540.h"
#include <math.h>

#define TWO_PI       6.28318530718f
#define SQRT3_DIV2   0.86602540378f

/* ---- 内部状态 ---- */

static float s_hz;                  /* 电角频率 (Hz)          */
static float s_amp;                 /* 调制度 (0‑1)           */
static float s_ts;                  /* 更新周期 (s)           */

static float s_sin, s_cos;          /* 当前 sin(θ), cos(θ)   */
static float s_sin_d, s_cos_d;     /* sin(Δ),  cos(Δ)       */

/* ---- 工具函数 ---- */

static float clampf(float x, float lo, float hi)
{
    return x < lo ? lo : (x > hi ? hi : x);
}

static uint16_t to_duty(float u01)
{
    return (uint16_t)(clampf(u01, 0.0f, 1.0f) * 1000.0f + 0.5f);
}

/** 仅在频率或 Ts 变化时调用，更新步进三角值 */
static void refresh_step(void)
{
    float d = TWO_PI * s_hz * s_ts;
    if (d == 0.0f) {
        s_sin_d = 0.0f;
        s_cos_d = 1.0f;
    } else {
        s_sin_d = sinf(d);
        s_cos_d = cosf(d);
    }
}

/* ---- 公共接口 ---- */

void SPWM_Init(uint32_t update_us, float elec_hz, float amplitude)
{
    s_ts  = (float)(update_us > 0 ? update_us : 1) * 1e-6f;
    s_hz  = elec_hz > 0.0f ? elec_hz : 0.0f;
    s_amp = clampf(amplitude, 0.0f, 1.0f);

    s_sin = 0.0f;
    s_cos = 1.0f;
    refresh_step();
}

void SPWM_SetElecHz(float hz)
{
    s_hz = hz > 0.0f ? hz : 0.0f;
    refresh_step();
}

void SPWM_SetAmplitude(float amp)
{
    s_amp = clampf(amp, 0.0f, 1.0f);
}

void SPWM_Update(void)
{
    /* ---- 旋转矩阵递推 ---- */
    float sn = s_sin * s_cos_d + s_cos * s_sin_d;
    float cn = s_cos * s_cos_d - s_sin * s_sin_d;
    s_sin = sn;
    s_cos = cn;

    /* 轻量归一化：牛顿一阶近似，抑制浮点累积漂移 */
    float r2 = s_sin * s_sin + s_cos * s_cos;
    float k  = 1.5f - 0.5f * r2;
    s_sin *= k;
    s_cos *= k;

    /* ---- 三相 SPWM：Ux = 0.5 + 0.5·m·sin(θ − phase) ---- */
    float m = 0.5f * s_amp;
    float ua = 0.5f + m *  s_sin;
    float ub = 0.5f + m * (-0.5f * s_sin - SQRT3_DIV2 * s_cos);
    float uc = 0.5f + m * (-0.5f * s_sin + SQRT3_DIV2 * s_cos);

    // DRV8313_SetDutyABC(to_duty(ua), to_duty(ub), to_duty(uc));
    MP6540_SetDutyABC(to_duty(ua), to_duty(ub), to_duty(uc));
}
