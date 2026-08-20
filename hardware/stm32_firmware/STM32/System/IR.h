#ifndef __IR_H
#define __IR_H
#include "stm32f10x.h"

// 宏定义：配置为数字引脚 PB0
#define IR_DO_GPIO_CLK    RCC_APB2Periph_GPIOB
#define IR_DO_GPIO_PORT   GPIOB
#define IR_DO_GPIO_PIN    GPIO_Pin_0

void IR_Init(void);
uint8_t IR_GetFire(void);

#endif

