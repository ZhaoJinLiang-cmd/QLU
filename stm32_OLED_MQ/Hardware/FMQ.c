#include "FMQ.h"
#include "stm32f10x.h"

void fmq_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(GPIOB, &GPIO_InitStructure);
    
    // 确保默认关闭（假设高电平有效）
    GPIO_SetBits(GPIOB, GPIO_Pin_1);  // 若低电平有效，则改为 GPIO_SetBits
}

// 蜂鸣器响（高电平有效）
void fmq_off(void)
{
    GPIO_SetBits(GPIOB, GPIO_Pin_1);
}

// 蜂鸣器静音
void fmq_on(void)
{
    GPIO_ResetBits(GPIOB, GPIO_Pin_1);
}
