#include "stm32f10x.h"

void Delay_us(uint32_t xus)
{
    SysTick->LOAD = 72 * xus;          // 72MHz 时钟，每 us 计数 72 次
    SysTick->VAL = 0x00;
    SysTick->CTRL = 0x00000005;        // 使能，使用 HCLK
    while (!(SysTick->CTRL & 0x00010000)); // 等待计数到 0
    SysTick->CTRL = 0x00000004;        // 关闭定时器
}

void Delay_ms(uint32_t xms)
{
    while (xms--)
        Delay_us(1000);
}

void Delay_s(uint32_t xs)
{
    while (xs--)
        Delay_ms(1000);
}
