#include "mq2.h"
#include "adc.h"

void MQ2_Init(void)
{
    // ADC 已经在 ADC_Common_Init 中初始化 PA0
}

uint16_t MQ2_GetData(void)
{
    // 获取 PA0 (ADC Channel 0) 的 10 次平均值
    return ADC_Get_Average(ADC_Channel_0, 10);
}
