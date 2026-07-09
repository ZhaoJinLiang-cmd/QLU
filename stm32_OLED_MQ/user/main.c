#include "stm32f10x.h"
#include <math.h>
#include "Delay.h"
#include "dht11.h"
#include "FMQ.h"
#include "OLED.h"
#include "serial.h"
#include "bh1750.h"
#include "IIC.h"
#include "PWM.h"
#include "hx711.h"
#include "LED.h"
#include "motor.h"
#include "NH3.h"               // NH3 头文件
#include <stdio.h>
#include <string.h>

// ============ 宏定义 ============
#define PREHEAT_SECONDS   5   // 非阻塞预热时间（秒），可改为 1800（30分钟）等

// ============ 全局变量 ============
u8  temp   = 0;
u8  humi   = 0;
u16 lux    = 0;
u8  rxBuf[128];
u8  rxLen  = 0;
char buffer[64];
float weight_kg = 0.2f;
uint8_t motor_speed_val = 0;

// NH3 相关
NH3_HandleTypeDef nh3;
float nh3_ppm = 0.0f;

// 非阻塞预热状态机
typedef enum {
    STATE_PREHEATING,   // 预热中
    STATE_CALIBRATING,  // 校准中（短暂阻塞）
    STATE_READY         // 就绪
} NH3_State_t;

NH3_State_t nh3_state = STATE_PREHEATING;
uint32_t preheat_counter = 0;   // 已预热秒数

// ============ 硬件控制宏 ============
#define LIGHT_ON()   LED1_ON()
#define LIGHT_OFF()  LED1_OFF()

// ============ 命令执行函数 ============
void Execute_Command(char *data, u8 len)
{
    for (int i = 0; i < len; i++) {
        switch (data[i]) {
            case 'F':
                motor_speed_val = 50;
                motor_speed(motor_speed_val);
//                OLED_showstring(0, 6, "Fan: ON  ");
                break;
            case 'f':
                motor_speed_val = 0;
                motor_speed(motor_speed_val);
//                OLED_showstring(0, 6, "Fan: OFF ");
                break;
            case 'L':
                LIGHT_ON();
//                OLED_showstring(0, 6, "Light:ON ");
                break;
            case 'l':
                LIGHT_OFF();
//                OLED_showstring(0, 6, "Light:OFF");
                break;
            // ===== 新增 N / n 控制 =====
            case 'N':   // 打开风扇 + 蜂鸣器响
                motor_speed_val = 50;          // 打开风扇
                motor_speed(motor_speed_val);
                fmq_on();                      // 蜂鸣器响
//                OLED_showstring(0, 6, "Alarm ON ");
                break;
            case 'n':   // 关闭风扇 + 蜂鸣器静音
                motor_speed_val = 0;
                motor_speed(motor_speed_val);
                fmq_off();                     // 蜂鸣器静音
//                OLED_showstring(0, 6, "Alarm OFF");
                break;
            default:
                break;
        }
    }
}
// ============ ADC 与 NH3 硬件初始化 ============
void NH3_Hardware_Init(void)
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_ADC1, ENABLE);

    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    ADC_InitTypeDef ADC_InitStructure;
    ADC_InitStructure.ADC_Mode = ADC_Mode_Independent;
    ADC_InitStructure.ADC_ScanConvMode = DISABLE;
    ADC_InitStructure.ADC_ContinuousConvMode = DISABLE;
    ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None;
    ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;
    ADC_InitStructure.ADC_NbrOfChannel = 1;
    ADC_Init(ADC1, &ADC_InitStructure);

    ADC_RegularChannelConfig(ADC1, ADC_Channel_0, 1, ADC_SampleTime_239Cycles5);

    ADC_Cmd(ADC1, ENABLE);
    ADC_ResetCalibration(ADC1);
    while(ADC_GetResetCalibrationStatus(ADC1));
    ADC_StartCalibration(ADC1);
    while(ADC_GetCalibrationStatus(ADC1));

    NH3_Init(&nh3, ADC1, ADC_Channel_0);
}

// ============ 主函数 ============
int main(void)
{
    /* 原有外设初始化 */
    IIC_init();
    OLED_init();
    Motor_Init();
    BH1750_Init();
    DHT11_Init();
    fmq_Init();
    Serial_Init();
    HX711_Init();
    LED_Init();
	
		LED1_OFF();
    /* 新增 NH3 硬件初始化 */
    NH3_Hardware_Init();

    /* OLED 固定标题（行号 0~7） */
    OLED_showchinese(0, 0, "温度：");
    OLED_showchinese(60, 0, "℃");
    OLED_showchinese(0, 2, "湿度：");
    OLED_showstring(60, 2, "RH");
    OLED_showchinese(0, 4, "光照：");


    // 显示初始状态（预热中）
    OLED_showstring(40, 6, "Warming..");  // 数值位置先显示提示

    NVIC_Configuration();

    while (1)
    {
        /* 1. 读取其他传感器（DHT11, BH1750） */
        DHT11_Read_Data(&temp, &humi);
        lux = BH1750_ReadLight_OneShot();

        /* 2. NH3 状态机处理（非阻塞） */
        switch (nh3_state) {
            case STATE_PREHEATING:
                preheat_counter++;   // 每秒累加（因为循环末尾 Delay_s(1)）
                // 显示剩余预热时间（可选），这里只显示状态
                OLED_showstring(40, 6, "Warming..");
                if (preheat_counter >= PREHEAT_SECONDS) {
                    nh3_state = STATE_CALIBRATING;
                }
                // 预热期间 nh3_ppm 保持为 0（或上次值）
                nh3_ppm = 0.0f;
                break;

            case STATE_CALIBRATING:
                // 执行校准（短暂阻塞，约几十毫秒）
                NH3_Calibrate(&nh3);
                nh3_state = STATE_READY;
								OLED_showstring(40, 6, "            ");
						OLED_showstring(0, 6, "NH3:");   // 标题固定在第6行第0列
                break;

            case STATE_READY:
                // 正常读取
                nh3_ppm = NH3_ReadPPM(&nh3) * 0.02;
                if (!isfinite(nh3_ppm)) nh3_ppm = 0.0f;
                // 显示数值（数值在第40列，ppm在80列）
                {
                    char nh3_str[8];
                    sprintf(nh3_str, "%.1f", nh3_ppm);
                    OLED_showstring(40, 6, nh3_str);
                    OLED_showstring(80, 6, "ppm");
                }
                break;

            default:
                break;
        }

        /* 3. 更新温湿度、光照数值 */
        OLED_shownumber(40, 0, temp, 2);
        OLED_shownumber(40, 2, humi, 2);
        OLED_shownumber(40, 4, lux, 4);

        /* 4. 串口发送数据（含氨气，若未就绪则传 0） */
        float send_nh3 = (nh3_state == STATE_READY) ? nh3_ppm : 0.0f;
        sprintf(buffer, "@T:%.1f,H:%.1f,L:%d,W:%.1f,NH3:%.1f\r\n",
                (float)temp, (float)humi, lux, weight_kg, send_nh3);
        Serial_SendPacket(buffer);

        /* 5. 接收并处理上位机命令（随时响应） */
        if (Serial_GetRxFlag() == 1) {
            Serial_GetRxPacket(rxBuf, &rxLen);
            // 显示收到的命令（可注释掉）
//            OLED_showstring(100, 6, "                ");
//            OLED_showstring(0, 6, (char *)rxBuf);
            Serial_SendString((char *)rxBuf);
            Serial_SendString("\r\n");
            Execute_Command((char *)rxBuf, rxLen);
        }

        /* 6. 延时 1 秒（作为计数基准） */
        Delay_s(1);
    }
}
