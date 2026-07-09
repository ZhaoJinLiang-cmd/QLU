#include "NH3.h"
#include <math.h>

#define CALIBRATION_SAMPLES  50    /* 校准时采样次数 */
#define ADC_TIMEOUT          0xFFFF /* ADC等待超时计数值 */

/**
 * @brief 初始化传感器句柄
 * @param nh3        传感器句柄指针
 * @param ADCx       ADC外设地址，如ADC1
 * @param ADC_Channel ADC通道号，如ADC_Channel_0
 */
void NH3_Init(NH3_HandleTypeDef *nh3, ADC_TypeDef *ADCx, uint8_t ADC_Channel)
{
    nh3->ADCx = ADCx;
    nh3->ADC_Channel = ADC_Channel;
    nh3->rl = 10000.0f;                     /* 默认负载电阻10kΩ */
    nh3->vc = 5.0f;                         /* 默认供电电压5V */
    nh3->r0 = 1.0f;                         /* 未校准前设为1，防止除零 */
    /* 默认经验公式：ppm = 116.602 * (Rs/R0)^(-2.769) */
    nh3->a = 116.6020682f;
    nh3->b = -2.769034857f;
}

/**
 * @brief 设置传感器外围电路参数
 */
void NH3_SetCircuit(NH3_HandleTypeDef *nh3, float rl, float vc)
{
    nh3->rl = rl;
    nh3->vc = vc;
}

/**
 * @brief 设置浓度计算公式的回归系数
 */
void NH3_SetRegression(NH3_HandleTypeDef *nh3, float a, float b)
{
    nh3->a = a;
    nh3->b = b;
}

/**
 * @brief 预热阻塞延时
 */
void NH3_WarmUp(uint32_t ms)
{
    /* 利用SysTick或简单循环延时，此处使用标准库提供的延时（需配置SysTick） */
    /* 如果SysTick未配置，可用软件延时循环替代 */
    uint32_t i;
    for(i = 0; i < ms; i++) {
        /* 假设系统时钟72MHz，粗略延时1ms */
        volatile uint32_t j;
        for(j = 0; j < 7200; j++);
    }
}

/**
 * @brief 读取传感器模拟电压
 * @return 电压值（V）
 */
float NH3_ReadVoltage(NH3_HandleTypeDef *nh3)
{
    uint16_t adc_val = 0;

    /* 开启ADC软件触发转换 */
    ADC_SoftwareStartConvCmd(nh3->ADCx, ENABLE);

    /* 等待转换结束 */
    uint32_t timeout = ADC_TIMEOUT;
    while(ADC_GetFlagStatus(nh3->ADCx, ADC_FLAG_EOC) == RESET) {
        if(--timeout == 0) break;
    }

    /* 读取转换结果 */
    adc_val = ADC_GetConversionValue(nh3->ADCx);

    /* 清除转换结束标志（可选） */
    ADC_ClearFlag(nh3->ADCx, ADC_FLAG_EOC);

    /* 参考电压3.3V，12位分辨率4096 */
    return (adc_val * 3.3f) / 4096.0f;
}

/**
 * @brief 计算传感器电阻 Rs
 * @return 电阻值（欧姆）
 */
float NH3_ReadRs(NH3_HandleTypeDef *nh3)
{
    float voltage = NH3_ReadVoltage(nh3);
    /* 避免电压过小导致除零错误 */
    if(voltage < 0.01f) voltage = 0.01f;
    return nh3->rl * (nh3->vc - voltage) / voltage;
}

/**
 * @brief 在洁净空气中校准 R0
 *        连续采样多次求Rs平均值
 */
void NH3_Calibrate(NH3_HandleTypeDef *nh3)
{
    float sum = 0;
    for(int i = 0; i < CALIBRATION_SAMPLES; i++) {
        sum += NH3_ReadRs(nh3);
        /* 每采集一次稍作延时 */
        for(volatile uint32_t d = 0; d < 7200*50; d++);
    }
    nh3->r0 = sum / CALIBRATION_SAMPLES;
}

/**
 * @brief 读取当前氨气浓度（ppm）
 * @return 浓度值
 */
float NH3_ReadPPM(NH3_HandleTypeDef *nh3)
{
    float rs = NH3_ReadRs(nh3);
    float ratio = rs / nh3->r0;
    return nh3->a * powf(ratio, nh3->b);
}
