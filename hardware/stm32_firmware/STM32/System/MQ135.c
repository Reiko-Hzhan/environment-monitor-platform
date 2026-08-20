#include "mq135.h"
#include "adc.h"
#include "Delay.h"

void MQ135_Init(void)
{
    // ADC 已经在 ADC_Common_Init 中初始化 PA1
}

uint16_t MQ135_GetData(void)
{
    return ADC_Get_Average(ADC_Channel_1, 10);
}

float MQ135_GetData_PPM(void)
{
    uint16_t adc_value = MQ135_GetData();
    
    // 转换为电压 (5V 系统参考)
    float Vol = ((float)adc_value * 5.0f / 4096.0f);
    
    // 防止除以 0 导致错误
    if(Vol <= 0.01f) Vol = 0.01f; 
    
    float RS = (5.0f - Vol) / (Vol * 0.5f);
    float R0 = 6.64f; 
    
    float ppm = pow(11.5428f * R0 / RS, 0.6549f);
    return ppm;
}
