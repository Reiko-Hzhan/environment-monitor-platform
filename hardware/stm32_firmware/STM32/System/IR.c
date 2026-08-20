#include "ir.h"

void IR_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    RCC_APB2PeriphClockCmd(IR_DO_GPIO_CLK, ENABLE);
    
    GPIO_InitStructure.GPIO_Pin = IR_DO_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU; // 上拉输入
    GPIO_Init(IR_DO_GPIO_PORT, &GPIO_InitStructure);
}
 
// 返回值：1 有火焰（低电平），0 无火焰（高电平）
uint8_t IR_GetFire(void)
{
    return !GPIO_ReadInputDataBit(IR_DO_GPIO_PORT, IR_DO_GPIO_PIN);
}
