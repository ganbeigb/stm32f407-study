/* ============================================================
 * 文件：main.c
 * 功能：STM32F407VET6 四灯流水灯（标准外设库 V1.8.0）
 * 硬件：PA1~PA4 各接一个 LED，低电平点亮（3V3 -> 1k -> LED -> PAx）
 * 内容：GPIO 输出配置 + 数组查表 + 取模循环
 * ============================================================ */

#include "stm32f4xx.h"

/* 四个 LED 引脚合成一个"掩码"：0x001E = 二进制 0001 1110
 * 想同时操作多个引脚，就把对应的宏按位或起来 */
#define LED_PINS (GPIO_Pin_1|GPIO_Pin_2|GPIO_Pin_3|GPIO_Pin_4)

int main(void)
{
    /* 配置单：先往结构体里填参数，再交给 GPIO_Init 一次性写进寄存器 */
    GPIO_InitTypeDef GPIO_InitStructure;

    /* 延时计数器。volatile 告诉编译器"别优化这个空循环"，否则延时会被删掉 */
    volatile uint32_t i;

    /* 引脚查表：下标 0~3 分别对应 PA1~PA4
     * 用数组代替一堆 if-else，k 变化时就自动切到下一个灯 */
    uint16_t ledio[4]={GPIO_Pin_1,GPIO_Pin_2,GPIO_Pin_3,GPIO_Pin_4};

    /* 当前要点亮第几个灯（0~3） */
    uint8_t k=0;
	
    /* 第一步：开 GPIOA 的时钟
     * 外设时钟默认是关的，不开时钟后面写寄存器全部无效，而且不会报错 */
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
	
    /* 第二步：把 PA1~PA4 配置成推挽输出 */
    GPIO_InitStructure.GPIO_Pin=LED_PINS;              /* 一次选中 4 个引脚 */
    GPIO_InitStructure.GPIO_Mode=GPIO_Mode_OUT;        /* 输出模式 */
    GPIO_InitStructure.GPIO_OType=GPIO_OType_PP;       /* 推挽：能主动输出高电平和低电平 */
    GPIO_InitStructure.GPIO_Speed=GPIO_Speed_50MHz;    /* 翻转速率档位，点灯用哪个都行 */
    GPIO_InitStructure.GPIO_PuPd=GPIO_PuPd_NOPULL;     /* 输出模式不需要内部上下拉 */
    GPIO_Init(GPIOA,&GPIO_InitStructure);              /* 提交配置，库函数写入 MODER 等寄存器 */

    /* 第三步：上电先全灭
     * ODR 寄存器复位值是 0，也就是低电平；不写这一行会四个灯全亮 */
	GPIO_SetBits(GPIOA,LED_PINS);

    /* 第四步：主循环，永不退出 */
    while(1)
    {
        /* 点亮第 k 个灯：输出低电平（这块板是低电平点亮） */
		GPIO_ResetBits(GPIOA,ledio[k]);

        /* 空循环延时，约几十毫秒
         * 缺点：时间不准，而且这段时间 CPU 什么都干不了
         * 第 2 讲会用 SysTick 定时器把它换掉 */
        for (i=0;i<2000000;i++){}

        /* 熄灭刚点亮的那个灯，保证任意时刻只有一盏灯亮 */
        GPIO_SetBits(GPIOA,ledio[k]);

        /* 换下一个灯：0->1->2->3->0
         * %4 保证 k 永远在 0~3 之间，不会越界 */
		k=(k+1)%4;
    }
}
