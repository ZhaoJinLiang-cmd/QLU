#ifndef __NH3_H
#define __NH3_H

#include "stm32f10x.h"

/* 传感器句柄结构体 */
typedef struct {
    ADC_TypeDef *ADCx;        /* ADC外设，如ADC1 */
    uint8_t ADC_Channel;      /* ADC通道，如ADC_Channel_0 */
    float rl;                 /* 负载电阻（欧姆），典型10kΩ */
    float vc;                 /* 传感器供电电压（V），典型5.0V */
    float r0;                 /* 洁净空气中的传感器电阻（欧姆） */
    float a;                  /* 浓度公式系数：ppm = a * (Rs/R0)^b */
    float b;                  /* 指数 b */
} NH3_HandleTypeDef;

void NH3_Init(NH3_HandleTypeDef *nh3, ADC_TypeDef *ADCx, uint8_t ADC_Channel);
void NH3_SetCircuit(NH3_HandleTypeDef *nh3, float rl, float vc);
void NH3_SetRegression(NH3_HandleTypeDef *nh3, float a, float b);
void NH3_WarmUp(uint32_t ms);
float NH3_ReadVoltage(NH3_HandleTypeDef *nh3);
float NH3_ReadRs(NH3_HandleTypeDef *nh3);
void NH3_Calibrate(NH3_HandleTypeDef *nh3);
float NH3_ReadPPM(NH3_HandleTypeDef *nh3);


#endif

