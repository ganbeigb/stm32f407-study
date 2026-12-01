# 第 3 讲 · 定时器 PWM（电机调速的地基）

> 对应模块：M3 ｜ 车上用途：**电机调速**
> 过关线：改占空比，灯（或电机）的亮度/转速明显变化

---

## 1. PWM 是什么

PWM = 脉冲宽度调制。一个周期内，高电平占的比例叫**占空比**：

```
占空比 25%:  ▁▁▁▔▁▁▁▔▁▁▁▔     平均电压 = 3.3V × 25%
占空比 75%:  ▁▔▔▔▁▔▔▔▁▔▔▔     平均电压 = 3.3V × 75%
```

灯看不出闪烁（频率够高），但**平均功率变了** → 亮度变。电机同理：占空比决定平均电压 → 转速。

**关键参数**：
- **频率**：1kHz~20kHz。太低电机会啸叫、灯会闪；太高驱动芯片跟不上。电机常用 10~20kHz
- **占空比**：0~100%，决定输出大小

## 2. 标准库产生 PWM 的固定套路

```
① 开 GPIO 和 TIM 的时钟
② 把引脚配成复用功能（AF），并选对 AF 编号
③ 配时基：预分频 PSC + 自动重装 ARR → 决定频率
④ 配输出通道：PWM 模式、极性、初始占空比
⑤ 使能定时器
⑥ 运行中改占空比：TIM_SetCompareX()
```

**频率公式**（TIM2~5 挂在 APB1，时钟 84MHz）：

```
PWM 频率 = 84MHz / ((PSC+1) × (ARR+1))
```

例：PSC=83（84MHz/84=1MHz），ARR=999 → 1MHz/1000 = **1kHz**。

## 3. 引脚与定时器通道的对应

F407 的引脚复用是固定的，查数据手册"Alternate function mapping"表：

| 引脚 | 定时器通道 | AF 编号 |
|---|---|---|
| PA1 | TIM2_CH2 / TIM5_CH2 | AF1 / AF2 |
| PA6 | TIM3_CH1 | AF2 |
| PA7 | TIM3_CH2 | AF2 |
| PB6 | TIM4_CH1 | AF2 |
| PB7 | TIM4_CH2 | AF2 |

本讲用 **PA1 = TIM2_CH2（AF1）**，正好是你板子上的灯，可以直接看到"呼吸灯"。

## 4. 代码：PA1 呼吸灯

```c
#include "stm32f4xx.h"

static void pwm_init(void)
{
    GPIO_InitTypeDef        GPIO_InitStructure;
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    TIM_OCInitTypeDef       TIM_OCInitStructure;

    /* ① 时钟 */
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2,  ENABLE);

    /* ② 引脚复用 */
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource1, GPIO_AF_TIM2);
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_1;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF;       /* ← 不再是 OUT */
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
    GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    /* ③ 时基：84MHz / 84 / 1000 = 1kHz */
    TIM_TimeBaseStructure.TIM_Prescaler     = 84 - 1;
    TIM_TimeBaseStructure.TIM_Period        = 1000 - 1;
    TIM_TimeBaseStructure.TIM_CounterMode   = TIM_CounterMode_Up;
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInit(TIM2, &TIM_TimeBaseStructure);

    /* ④ 通道 2：PWM1 模式，高电平有效 */
    TIM_OCInitStructure.TIM_OCMode      = TIM_OCMode_PWM1;
    TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStructure.TIM_OCPolarity  = TIM_OCPolarity_High;
    TIM_OCInitStructure.TIM_Pulse       = 0;
    TIM_OC2Init(TIM2, &TIM_OCInitStructure);

    TIM_ARRPreloadConfig(TIM2, ENABLE);
    TIM_Cmd(TIM2, ENABLE);                              /* ⑤ 启动 */
}
```

运行中改占空比（0~1000）：

```c
TIM_SetCompare2(TIM2, 500);   /* 50% */
```

呼吸灯主循环：

```c
int main(void)
{
    uint16_t d;
    pwm_init();
    while (1)
    {
        for (d = 0; d <= 1000; d += 10) { TIM_SetCompare2(TIM2, d); delay_ms(5); }
        for (d = 1000; d > 0; d -= 10)  { TIM_SetCompare2(TIM2, d); delay_ms(5); }
    }
}
```

## 5. 现象

PA1 上的灯从暗到亮、再从亮到暗，循环。

> **注意极性**：你的灯是低电平点亮。PWM 高电平占空比 0 时，引脚一直低 → **最亮**；占空比 1000 时一直高 → **灭**。所以看起来是"反的"，这是对的。
> 电机章节要按"驱动芯片输入高=转得快"来理解，别被灯带偏。

## 6. 坑位表

| 现象 | 原因 |
|---|---|
| 灯不亮也不呼吸 | 引脚没配成 `GPIO_Mode_AF`，或 `GPIO_PinAFConfig` 的 AF 编号错 |
| 亮度不变 | 忘了 `TIM_Cmd(TIM2, ENABLE)` |
| 改 `TIM_SetCompare2` 没反应 | 定时器选错（应为 TIM2），通道号错（CH2 用 `SetCompare2`） |
| 灯很暗/频闪 | 频率太低（<100Hz），加大 ARR 或改 PSC |
| 编译报 `TIM_OCInitTypeDef` 未定义 | 没加 `stm32f4xx_tim.c` 到工程 |

## 7. 从灯到电机

电机不能直接接 IO（电流不够），中间要有**驱动芯片**（TB6612 / DRV8833 / A4950）：

```
MCU PWM ──→ 驱动芯片 ──→ 电机
MCU DIR ──→ 驱动芯片（决定正反转）
```

- `PWM` 决定转速（占空比）
- `DIR` 决定方向（普通 GPIO）
- 同一个定时器的两个通道，可以分别控制左右轮

所以本讲是电机调速的直接地基，**先把灯调出"亮暗连续变化"，换到电机就是"转速连续变化"**。

## 8. 动手任务

1. 把 PSC 改成 `84-1`、ARR 改成 `100-1`，频率变 10kHz，看灯还闪不闪（应该看不出闪）
2. 写一个函数 `motor_set(int16_t speed)`：正数正转、负数反转、0 停（先用灯模拟：正数亮度递增）
3. 思考：如果两个轮子要独立调速，定时器该怎么分配通道？

## 9. 新概念

| 概念 | 说明 |
|---|---|
| 占空比 | 一个周期里高电平的比例 |
| PSC / ARR | 预分频 / 自动重装，共同决定频率 |
| 复用功能 AF | 引脚交给外设（定时器）控制 |
| PWM1 模式 | 计数器 < CCR 时输出有效电平 |
| `TIM_SetCompareX` | 运行中改占空比 |
