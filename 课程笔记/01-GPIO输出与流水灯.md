# 第 1 讲 · GPIO 输出与流水灯

> 对应工程：`D:\智能车学习\stm32f407\1gpio输出`
> 状态：✅ 已完成（四灯轮流点亮）
> 过关线：PA1→PA2→PA3→PA4 依次点亮，循环

---

## 1. 引脚 = 位（这一讲的核心）

GPIOA 有一个 16 位输出寄存器 `ODR`，**第几位就是第几个脚**：

```
位号:  15 14 13 12 11 10  9  8  7  6  5  4  3  2  1  0
引脚: PA15 ......................................... PA1 PA0
```

所以库里的宏就是"1 左移 n 位"：

```c
#define GPIO_Pin_0   ((uint16_t)0x0001)   /* 1<<0 */
#define GPIO_Pin_1   ((uint16_t)0x0002)   /* 1<<1 */
#define GPIO_Pin_4   ((uint16_t)0x0010)   /* 1<<4 */
#define GPIO_Pin_15  ((uint16_t)0x8000)   /* 1<<15 */
```

**同时操作多个脚 = 把宏按位或起来：**

```c
#define LED_ALL_PINS  (GPIO_Pin_1 | GPIO_Pin_2 | GPIO_Pin_3 | GPIO_Pin_4)
/* = 0x001E = 二进制 0001 1110 */
```

### 注意：不是所有寄存器都是"1 位 1 脚"

| 寄存器 | 每脚位数 | 用途 |
|---|---|---|
| `ODR` / `IDR` / `BSRRL` / `BSRRH` | 1 位 | 电平、置位复位 |
| `OTYPER` | 1 位 | 推挽/开漏 |
| `MODER` / `OSPEEDR` / `PUPDR` | 2 位 | 模式、速度、上下拉 |
| `AFR[0]` / `AFR[1]` | 4 位 | 复用功能编号 |

`GPIO_Pin_x` 只能用在"1 位 1 脚"的寄存器上；配置类寄存器由 `GPIO_Init()` 内部换算。

## 2. GPIO 输出的两个函数

```c
void GPIO_SetBits  (GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin);
void GPIO_ResetBits(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin);
```

| 函数 | 输出 | 你板子上的现象（低电平点亮） |
|---|---|---|
| `GPIO_SetBits` | 高电平 | 灯**灭** |
| `GPIO_ResetBits` | 低电平 | 灯**亮** |

名字里的 Set/Reset 说的是**电平**，不是灯的亮灭——很多教程写反，是因为他们的板子高电平点亮。

内部实现（从库里抠出来的）：

```c
void GPIO_SetBits(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin)
{
  GPIOx->BSRRL = GPIO_Pin;     // 低 16 位：写 1 → 输出高
}
void GPIO_ResetBits(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin)
{
  GPIOx->BSRRH = GPIO_Pin;     // 独立高 16 位：写 1 → 输出低
}
```

**为什么不用 `GPIOA->ODR |= 0x0002`？** 那是"读-改-写"三步，中途来了中断会覆盖别的脚；`BSRR` 是一步，原子操作。

> 标准库头文件里**没有** `GPIOA->BSRR` 这个成员，只有 `BSRRL` / `BSRRH`；写 `BSRR` 是 HAL 的写法。

## 3. 同族函数速查

| 函数 | 用途 |
|---|---|
| `GPIO_WriteBit(GPIOA, GPIO_Pin_1, Bit_SET)` | 单个脚写高/低 |
| `GPIO_Write(GPIOA, 0x001E)` | 一次写整个 16 位输出（没写的脚也会被改） |
| `GPIO_ToggleBits(GPIOA, GPIO_Pin_1)` | 翻转（V1.8.0 有） |
| `GPIO_ReadOutputDataBit()` | 读当前输出 |
| `GPIO_ReadInputDataBit()` | 读引脚实际电平（输入用） |

## 4. 流水灯代码

```c
#include "stm32f4xx.h"

#define LED_PINS  (GPIO_Pin_1 | GPIO_Pin_2 | GPIO_Pin_3 | GPIO_Pin_4)

int main(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    volatile uint32_t i;
    static const uint16_t ledio[4] = { GPIO_Pin_1, GPIO_Pin_2, GPIO_Pin_3, GPIO_Pin_4 };
    uint8_t k = 0;

    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = LED_PINS;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_NOPULL;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    GPIO_SetBits(GPIOA, LED_PINS);      /* ① 上电先全灭 */

    while (1)
    {
        GPIO_ResetBits(GPIOA, ledio[k]);   /* ② 点亮当前 */
        for (i = 0; i < 2000000; i++) { }  /* ③ 等一会儿 */
        GPIO_SetBits(GPIOA, ledio[k]);     /* ④ 熄掉它 */
        k = (k + 1) % 4;                   /* ⑤ 换下一个 */
    }
}
```

### 三个关键点

**① 为什么必须显式全灭**

GPIO 的 `ODR` **复位值是 0x00000000**，也就是四个脚上电默认全是低电平 → **四个灯全亮**。不写这一行，开头会看到"四灯全亮 → 三个 → 两个 → 一个"的怪现象。

> 原则：凡依赖初始状态的地方，都自己显式设一次，别赌复位值。

**② 为什么用数组查表**

`ledio[k]` 把"第几个"映射成"哪个引脚宏"。以后改成 8 个灯，只改数组长度和 `% 8`，逻辑不动。
`static const` 让它放在 Flash 里，不占 RAM，也不用每次进函数重新构造。

**③ 为什么用 `% 4`**

`k = (k + 1) % 4` 保证 k 永远在 0~3。比 `if (k >= 4) k = 0` 更直白。

> 注意 `k` 是 `uint8_t`，`k++` 到 255 会回绕成 0，所以显式取模是必要的。

## 5. 现象

四灯轮流亮，每个约停几十毫秒。想慢一点就把 `2000000` 加大。

> 这个延时**不准**（取决于编译优化），第 2 讲会换成 SysTick。

## 6. 坑位表

| 现象 | 原因 |
|---|---|
| 只有一盏灯闪 | `GPIO_Pin` 只写了一个脚，没用 `LED_PINS` |
| 灯全亮或全灭不流水 | `ResetBits`/`SetBits` 用反 |
| 同时亮两盏 | 上一轮没熄，或者 `k` 没取模 |
| 顺序乱 | 数组里引脚顺序写错 |
| 开头三个灯一起亮 | 忘了初始化全灭 |

## 7. 动手任务

1. 改成 **PA1 和 PA3 交替**（数组改 2 个元素，`% 2`）
2. 改成"两灯一组"移动：`PA1+PA2` → `PA3+PA4`
3. 思考：如果板子是**高电平点亮**，代码要改哪两个函数？

## 8. 引入的新概念

| 概念 | 说明 |
|---|---|
| 位掩码 | 一个整数代表"哪些脚"，用 `|` 组合 |
| 数组查表 | `ledio[k]`，用下标换引脚 |
| `static const` | 常量放 Flash，只此一份 |
| `%` 取模 | 让计数器在 0~N-1 循环 |
| 复位值 | 寄存器上电的默认值，不能想当然 |
