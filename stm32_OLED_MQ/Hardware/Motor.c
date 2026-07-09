#include "stm32f10x.h"
#include "PWM.h"

#define STBY_PIN    GPIO_Pin_0
#define STBY_PORT   GPIOB

void Motor_Init(void)
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4 | GPIO_Pin_5;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    GPIO_InitStructure.GPIO_Pin = STBY_PIN;
    GPIO_Init(GPIOB, &GPIO_InitStructure);
    GPIO_SetBits(STBY_PORT, STBY_PIN);   // 默认使能

    PWM_Init();
}

void motor_speed(int8_t speed)
{
    if (speed > 0) {
        GPIO_SetBits(STBY_PORT, STBY_PIN);
        GPIO_SetBits(GPIOA, GPIO_Pin_4);
        GPIO_ResetBits(GPIOA, GPIO_Pin_5);
        PWM_Setcompare3(speed);
    } else if (speed == 0) {
        PWM_Setcompare3(0);
        GPIO_ResetBits(STBY_PORT, STBY_PIN);
    } else {
        GPIO_SetBits(STBY_PORT, STBY_PIN);
        GPIO_ResetBits(GPIOA, GPIO_Pin_4);
        GPIO_SetBits(GPIOA, GPIO_Pin_5);
        PWM_Setcompare3(-speed);
    }
}
