#ifndef __MQ135_H
#define __MQ135_H
#include "stm32f10x.h"
#include "math.h"

void MQ135_Init(void);
uint16_t MQ135_GetData(void);
float MQ135_GetData_PPM(void);

#endif
