#ifndef __HX711_H
#define	__HX711_H
#include "stm32f10x.h"
#include "delay.h"
#include "math.h"


/***************根据自己需求更改****************/
// HX711 GPIO宏定义
#define		HX711_GPIO_CLK									RCC_APB2Periph_GPIOB
#define 	HX711_SCK_GPIO_PORT							GPIOB
#define 	HX711_SCK_GPIO_PIN							GPIO_Pin_4
#define 	HX711_DT_GPIO_PORT							GPIOB
#define 	HX711_DT_GPIO_PIN								GPIO_Pin_5
/*********************END**********************/

#define HX711_SCK_H				GPIO_SetBits(HX711_SCK_GPIO_PORT,HX711_SCK_GPIO_PIN);
#define HX711_SCK_L				GPIO_ResetBits(HX711_SCK_GPIO_PORT,HX711_SCK_GPIO_PIN);

#define HX711_DT					GPIO_ReadInputDataBit(HX711_DT_GPIO_PORT, HX711_DT_GPIO_PIN)



void HX711_Init(void);
unsigned long HX711_GetData(void);

#endif /* __ADC_H */

