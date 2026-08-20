#ifndef __RELAY_H
#define __RELAY_H

#include "stm32f10x.h"

void Relay_Init(void);
void Relay_SetFan(uint8_t on);
void Relay_SetPump(uint8_t on);
void Relay_SetByType(const char *type, const char *value);
uint8_t Relay_GetFanState(void);
uint8_t Relay_GetPumpState(void);

#endif
