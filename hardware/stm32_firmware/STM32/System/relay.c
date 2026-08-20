#include "relay.h"
#include <string.h>

#define RELAY_GPIO_PORT                GPIOB
#define RELAY_GPIO_CLK                 RCC_APB2Periph_GPIOB
#define FAN_RELAY_PIN                  GPIO_Pin_12
#define PUMP_RELAY_PIN                 GPIO_Pin_13
/* 1: high level active, 0: low level active */
#define RELAY_ACTIVE_HIGH              1

static void Relay_SetRaw(uint16_t pin, uint8_t on)
{
    if (RELAY_ACTIVE_HIGH)
    {
        if (on)
        {
            GPIO_SetBits(RELAY_GPIO_PORT, pin);
        }
        else
        {
            GPIO_ResetBits(RELAY_GPIO_PORT, pin);
        }
    }
    else
    {
        if (on)
        {
            GPIO_ResetBits(RELAY_GPIO_PORT, pin);
        }
        else
        {
            GPIO_SetBits(RELAY_GPIO_PORT, pin);
        }
    }
}

void Relay_Init(void)
{
    GPIO_InitTypeDef gpio;
    RCC_APB2PeriphClockCmd(RELAY_GPIO_CLK, ENABLE);

    gpio.GPIO_Pin = FAN_RELAY_PIN | PUMP_RELAY_PIN;
    gpio.GPIO_Mode = GPIO_Mode_Out_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(RELAY_GPIO_PORT, &gpio);

    Relay_SetRaw(FAN_RELAY_PIN, 0);
    Relay_SetRaw(PUMP_RELAY_PIN, 0);
}

void Relay_SetFan(uint8_t on)
{
    Relay_SetRaw(FAN_RELAY_PIN, on ? 1U : 0U);
}

void Relay_SetPump(uint8_t on)
{
    Relay_SetRaw(PUMP_RELAY_PIN, on ? 1U : 0U);
}

void Relay_SetByType(const char *type, const char *value)
{
    uint8_t on = 0;

    if ((strcmp(value, "ON") == 0) || (strcmp(value, "on") == 0) || (strcmp(value, "1") == 0))
    {
        on = 1;
    }

    if (strcmp(type, "fan") == 0)
    {
        Relay_SetFan(on);
    }
    else if (strcmp(type, "pump") == 0)
    {
        Relay_SetPump(on);
    }
}

uint8_t Relay_GetFanState(void)
{
    if (RELAY_ACTIVE_HIGH)
    {
        return (GPIO_ReadOutputDataBit(RELAY_GPIO_PORT, FAN_RELAY_PIN) == Bit_SET) ? 1U : 0U;
    }
    return (GPIO_ReadOutputDataBit(RELAY_GPIO_PORT, FAN_RELAY_PIN) == Bit_RESET) ? 1U : 0U;
}

uint8_t Relay_GetPumpState(void)
{
    if (RELAY_ACTIVE_HIGH)
    {
        return (GPIO_ReadOutputDataBit(RELAY_GPIO_PORT, PUMP_RELAY_PIN) == Bit_SET) ? 1U : 0U;
    }
    return (GPIO_ReadOutputDataBit(RELAY_GPIO_PORT, PUMP_RELAY_PIN) == Bit_RESET) ? 1U : 0U;
}
