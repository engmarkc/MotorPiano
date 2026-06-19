# 🎹 Motor Piano — 用 BLDC 电机弹钢琴

[网页弹钢琴](www.engmarkc.com/piano) www.engmarkc.com/piano
> 基于 STM32F103 + MP6540 的开环 SPWM 电机发声项目。通过精确控制无刷电机的电磁激励频率，使电机定子产生可听频段的振动，实现"电机弹钢琴"的效果。

---
### 为什么电机能发出声音？

三相 BLDC (无刷直流) 电机本质上是一个电磁系统。
当我们给电机三相绕组通入互差 120°的三相正弦电流时，绕组会产生一个旋转磁场。

在开环SPWM驱动电机时，如果磁场的电频率较高，电机转子无法跟随旋转磁场，高速旋转的磁场就会使转子发生小范围的振动，振动的频率接近旋转磁场的电频率。
关键物理过程如下：

```
交变电流 → 交变磁场 → 定子与转子间交变电磁力 → 定子机械振动 → 空气振动 → 声音
```

**如果我们精确控制这个电磁激励的频率，使其恰好等于某个音符的频率，电机就会"唱出"那个音符！**

| 音符 | 频率 (Hz) | 效果 |
|------|-----------|------|
| C4 (中央 Do) | 261.63 | 以 261.63 Hz 驱动电机，电机就会发出 Do 的声音 |
| A4 (标准 La) | 440.00 | 以 440 Hz 驱动电机，电机就会发出标准音高 La |
| C5 (高音 Do) | 523.25 | 以 523.25 Hz 驱动，电机发出高八度的 Do |

电机的定子铁芯和外壳就像一个**扬声器振膜**，虽然音质远不如真正的扬声器，但足以清晰地辨别出音高旋律。

### SPWM 如何控制音高？

SPWM (Sinusoidal Pulse Width Modulation，正弦脉宽调制) 是驱动三相电机的标准方法。其原理是：
```
目标: 让电机绕组中流过正弦电流
问题: MCU 只能输出数字信号 (高/低)
方案: 用 PWM 的占空比来"模拟"正弦波 → SPWM
```
三相 SPWM 的数学表达：
```
Ua = 0.5 + 0.5 × m × sin(θ)           ← A 相
Ub = 0.5 + 0.5 × m × sin(θ - 120°)    ← B 相
Uc = 0.5 + 0.5 × m × sin(θ + 120°)    ← C 相
```
其中：
- **θ**是电角度，随时间线性增长：`θ(t) = 2π × f × t`
- **f** 就是电角频率
- **m** 是调制度 (0\~1)，控制振幅

所以：
- **改变 f → 改变音高**（Do Re Mi...）
- **改变 m → 改变音量**（强弱）

整个系统每 100 µs (10 kHz) 更新一次三相占空比，连续的 PWM 脉冲在电机绕组的电感作用下被"滤波"成近似正弦的电流波形。

### 开环 vs 闭环

|         | 闭环 FOC    | 本项目（开环 SPWM） |
| ------- | --------- | ------------ |
| 是否需要编码器 | ✅ 需要      | ❌ 不需要        |
| 转子位置    | 实时检测      | 不关心          |
| 目标      | 精确控制转矩/转速 | 只关心电磁振动频率    |

### 硬件需求

| 组件   | 型号 / 规格                |
| ---- | ---------------------- |
| MCU  | STM32F103C8T6          |
| 电机驱动 | MP6540 三相半桥 / DRV8313     |
| 电机   | 任意 BLDC / 云台电机         |
| 调试器  | ST-Link V2 / CMSIS-DAP |
| 电源   | 5\~12V                 |

**接线：**

```
STM32         MP6540           电机
PA8  ────────► INHC (PWM_C) ──► Phase C
PA9  ────────► INHB (PWM_B) ──► Phase B
PA10 ────────► INHA (PWM_A) ──► Phase A
PB3  ────────► ENA
PB4  ────────► ENB
PB5  ────────► ENC
PB9  ────────► nSLEEP
PB8  ◄──────── nFAULT
PA2  ────────► (UART TX)
PA3  ◄──────── (UART RX)
GND  ────────► GND
```

### 硬件设计

项目提供完整的硬件原理图与 PCB 设计文件，位于 `Hardware/` 目录下，使用**嘉立创 EDA**（专业版）打开及编辑。

| 文件 | 说明 |
| ---- | ---- |
| `mp6540_2026-06-19.epro` | 嘉立创 EDA 工程文件，包含原理图与 PCB 布局 |
| `SCH_Schematic9.png` | 原理图预览 |

成品展示:

![](https://www.engmarkc.com/picgo/2026/06/19/mmexport1781841618373.jpg)

<video controls width="100%" style="max-width: 720px; border-radius: 8px;">
  <source src="https://www.engmarkc.com/picgo/2026/06/19/mmexport1781841623677.mp4" type="video/mp4">
</video>

### 软件架构与文件说明

```
.
├── Code/
│   ├── Algorithm/                  # 算法层
│   │   ├── spwm.c / spwm.h        # 开环三相 SPWM 发生器（旋转矩阵递推）
│   │   └── music.c / music.h      # 音符频率映射、发声控制、旋律播放
│   └── Drivers/                    # 驱动层
│       ├── mp6540.c / mp6540.h     # MP6540 三相 PWM 驱动 (TIM1)
│       ├── timer.c / timer.h       # TIM2 周期中断 (SPWM 更新时钟源)
│       ├── delay.c / delay.h       # SysTick 阻塞延时
│       ├── uart.c / uart.h         # USART2 底层收发
│       └── protocol.c / protocol.h # Piano 串口协议解析 + 命令队列
├── User/
│   ├── main.c                      # 主程序入口
│   ├── stm32f10x_it.c              # 中断服务 (TIM2 → SPWM_Update)
│   ├── stm32f10x_it.h
│   ├── stm32f10x_conf.h            # 标准外设库配置
│   └── stm32f10x.h
├── Core/                           # 启动文件 & 链接脚本
├── Libraries/                      # CMSIS & StdPeriph 库（不修改）
├── Hardware/                      # 硬件原理图 & PCB
│   ├── mp6540_2026-06-19.epro     # 嘉立创 EDA 工程文件
│   └── SCH_Schematic9.png         # 原理图预览
├── Tools/                          # OpenOCD 配置 & SVD
├── WebSerial/                      # 浏览器 Web Serial 控制界面
├── CMakeLists.txt                  # CMake 构建脚本
└── README.md                       # 本文档
```

### 模块职责

| 模块         | 层级  | 职责                     |
| ---------- | --- | ---------------------- |
| `mp6540`   | 驱动  | 初始化 TIM1 PWM，设置占空比，使能控制 |
| `timer`    | 驱动  | 初始化 TIM2 周期中断          |
| `delay`    | 驱动  | SysTick 阻塞延时           |
| `uart`     | 驱动  | USART2 收发，含 USART2 ISR |
| `protocol` | 驱动  | 帧解析状态机 + 环形命令队列        |
| `spwm`     | 算法  | 三相 SPWM 波形生成           |
| `music`    | 算法  | 音符编号→频率映射，发声控制         |

---
### 串口协议
上位机通过 UART (115200) 发送 6 字节帧控制电机发声：

```
字节    含义            取值
[0]     帧头            0xAA (固定)
[1]     命令            0x01 = NOTE_ON (开始发声)
                        0x02 = NOTE_OFF (停止发声)
[2]     音符编号        见下表
[3]     保留            (可填 0x00)
[4]     力度            0~255 → 调制度 0.0~1.0 (仅 NOTE_ON 有效)
[5]     校验            bytes[0] XOR [1] XOR [2] XOR [3] XOR [4]
```

### 音符编号映射

```
编号    音符     频率(Hz)     │  编号    音符     频率(Hz)     │  编号    音符     频率(Hz)
 1      C3      130.81       │  11      C4      261.63       │  21      C5      523.25
 2      D3      146.83       │  12      D4      293.66       │  22      D5      587.33
 3      E3      164.81       │  13      E4      329.63       │  23      E5      659.25
 4      F3      174.61       │  14      F4      349.23       │  24      F5      698.46
 5      G3      196.00       │  15      G4      392.00       │  25      G5      783.99
 6      A3      220.00       │  16      A4      440.00       │  26      A5      880.00
 7      B3      246.94       │  17      B4      493.88       │  27      B5      987.77
 0 = 休止符
```

### WebSerial

项目提供 `WebSerial/` 页面，可在支持 Web Serial 的浏览器中直接控制电机发声。

使用方法：
1. 在浏览器中打开 `WebSerial/index.html`。
2. 点击“连接设备”，选择 STM32 串口设备。
3. 选择音符和力度后，点击“发声”或“停止”。
4. 页面会生成符合串口协议的 6 字节命令帧并通过 Web Serial 发送。

演示视频:
<video controls width="100%" style="max-width: 720px; border-radius: 8px;">
  <source src="https://www.engmarkc.com/picgo/2026/06/16/MotorPiano_video.mp4" type="video/mp4">
</video>
