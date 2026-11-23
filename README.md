# STM32F407 标准库学习工程

从零开始学 STM32F407VET6，用**标准外设库（StdPeriph V1.8.0）**开发，不用 HAL。
每一讲一个外设、一个可运行的小程序，按讲次提交 git。

## 硬件与工具

| 项 | 内容 |
|---|---|
| 主控 | STM32F407VET6 核心板（512KB Flash / 128KB RAM，8MHz 晶振 → 168MHz） |
| 下载 | ST-Link（SWD）；备用 CH340 串口 ISP（PA9/PA10） |
| IDE | Keil MDK 5.24a，ARMCC 5.06（AC5） |
| 库 | STM32F4xx StdPeriph V1.8.0（2016-11-09，官方最后一版） |

## 目录结构

```
my_first_project/
├─ my_first_project.uvprojx    Keil 工程
├─ User/                       自己写的代码（每讲主要改这里）
│   ├─ main.c
│   ├─ stm32f4xx_conf.h        标准库配置：用哪个外设开哪个头文件
│   └─ system_stm32f4xx.c      时钟初始化（SystemInit → 168MHz）
├─ Startup/                    startup_stm32f40_41xxx.s
├─ Libraries/                  ST 标准库（不要改）
│   ├─ CMSIS/
│   └─ STM32F4xx_StdPeriph_Driver/
└─ 步骤清单.md                  第 0 讲：从零新建工程的完整操作
```

## 学习路线

| 讲 | 内容 | 产出 | 状态 |
|---|---|---|---|
| 0 | 从零新建工程（选器件、加文件、配 4 处设置） | 能编译的空工程 | ✅ |
| 1 | GPIO 输出：点灯、流水灯 | LED 闪烁 | ⬜ |
| 2 | GPIO 深入：推挽/开漏/上下拉/速度 | 对比实验 | ⬜ |
| 3 | GPIO 输入 + 按键消抖 | 按键控制 LED | ⬜ |
| 4 | EXTI 外部中断 + NVIC | 中断翻转 LED | ⬜ |
| 5 | SysTick / TIM 定时中断 | 定时器替代 delay | ⬜ |
| 6 | TIM PWM + 输入捕获 | 呼吸灯、测频率 | ⬜ |
| 7 | USART 中断收发 + 简单协议 | 串口控制 LED | ⬜ |
| 8 | ADC + DMA | 采集电压并打印 | ⬜ |
| 9 | I2C / SPI | 驱动 OLED / W25Q | ⬜ |
| 10 | FSMC + 综合小项目 | 待定 | ⬜ |

## 提交约定

- 每讲做完提交一次，message 格式：`第N讲: 做了什么`
- 编译产物（`Objects/`、`Listings/`、`*.hex`、`*.uvguix.*`）已在 `.gitignore` 里排除
- `Libraries/` 是 ST 的库，除非升级版本，否则不提交改动

## 编译方法

1. 双击 `my_first_project.uvprojx`
2. `F7` 编译，看到 `0 Error(s), 0 Warning(s)` 即可
3. `F8` 用 ST-Link 下载（ST-Link 的 3.3V 不要接板子）

## 备注

- 标准库 V1.8.0 之后 ST 已停止维护，新项目官方推荐 HAL/CubeF4；本项目为了学原理坚持用标准库
- `Libraries/` 版权归 STMicroelectronics，遵循 MCD-ST Liberty SW License Agreement V2
