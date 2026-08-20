#ifndef __ADC_H
#define __ADC_H
#include "stm32f10x.h"

void ADC_Common_Init(void);
uint16_t ADC_Get_Value(uint8_t ADC_Channel);
uint16_t ADC_Get_Average(uint8_t ADC_Channel, uint8_t times);

#endif
