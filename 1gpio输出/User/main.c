#include "stm32f4xx.h"
#define LED_PINS (GPIO_Pin_1|GPIO_Pin_2|GPIO_Pin_3|GPIO_Pin_4)

int main(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    volatile uint32_t i;
	uint16_t ledio[4]={GPIO_Pin_1,GPIO_Pin_2,GPIO_Pin_3,GPIO_Pin_4};
	uint8_t k=0;
	
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
	
    GPIO_InitStructure.GPIO_Pin=LED_PINS;
    GPIO_InitStructure.GPIO_Mode=GPIO_Mode_OUT;
    GPIO_InitStructure.GPIO_OType=GPIO_OType_PP;
    GPIO_InitStructure.GPIO_Speed=GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_PuPd=GPIO_PuPd_NOPULL;
    GPIO_Init(GPIOA,&GPIO_InitStructure);

	GPIO_SetBits(GPIOA,LED_PINS);
    while(1)
    {
		GPIO_ResetBits(GPIOA,ledio[k]);
        for (i=0;i<2000000;i++){}
        GPIO_SetBits(GPIOA,ledio[k]);
		k=(k+1)%4;
    }
}
