#include "stm32f10x.h"                  // Device header

void PWM_Init(void)
{
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2,ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);
	
	
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode=GPIO_Mode_AF_PP;
	GPIO_InitStructure.GPIO_Pin=GPIO_Pin_2;
	GPIO_InitStructure.GPIO_Speed=GPIO_Speed_50MHz;
	
	GPIO_Init(GPIOA,&GPIO_InitStructure);
	
	
	TIM_InternalClockConfig(TIM2);    //TIM2时基单元由内部时钟来驱动
	
	TIM_TimeBaseInitTypeDef TIM_baseInitStructure;    //时基单元配置
	TIM_baseInitStructure.TIM_ClockDivision=TIM_CKD_DIV1;
	TIM_baseInitStructure.TIM_CounterMode=TIM_CounterMode_Up;
	TIM_baseInitStructure.TIM_Period=100-1;     //ARR
	TIM_baseInitStructure.TIM_Prescaler=720-1;   //PSC
	TIM_baseInitStructure.TIM_RepetitionCounter=0;
	TIM_TimeBaseInit(TIM2,&TIM_baseInitStructure);
	
	TIM_OCInitTypeDef TIM_OCInitstructure;
	TIM_OCStructInit(&TIM_OCInitstructure);
	TIM_OCInitstructure.TIM_OCMode=TIM_OCMode_PWM1;      //输出比较模式
	TIM_OCInitstructure.TIM_OCPolarity=TIM_OCPolarity_High;     
	TIM_OCInitstructure.TIM_OutputState=TIM_OutputState_Enable;
	TIM_OCInitstructure.TIM_Pulse=10;     //CCR
	
	TIM_OC3Init(TIM2,&TIM_OCInitstructure);
	TIM_Cmd(TIM2,ENABLE);
}

void PWM_Setcompare3(uint16_t compare)
{
	TIM_SetCompare3(TIM2,compare);
}
