#include "stm32f4xx.h"
int main(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    volatile uint32_t i;

    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_1;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_NOPULL;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    while (1)
    {
        GPIO_ResetBits(GPIOA, GPIO_Pin_1);
        for (i = 0; i < 2000000; i++) { }
        GPIO_SetBits(GPIOA, GPIO_Pin_1);
        for (i = 0; i < 2000000; i++) { }
    }
}
