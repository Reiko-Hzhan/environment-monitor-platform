#ifndef APP_CLOUD_H
#define APP_CLOUD_H

#include "stm32f10x.h"
#include "app_sensor.h"

typedef void (*AppCloudLineHandler)(const char *line);

void AppCloud_Init(void);
uint8_t AppCloud_Connect(void);
void AppCloud_PollIncoming(AppCloudLineHandler handler);

uint8_t AppCloud_PublishRegister(void);
uint8_t AppCloud_PublishStatus(uint8_t status);
uint8_t AppCloud_PublishData(const AppSensorData *data);
uint8_t AppCloud_PublishAck(int commandId, const char *result, const char *message);

void AppCloud_Tick(uint16_t addMs);
void AppCloud_TrySyncTime(void);

uint8_t AppCloud_IsReady(void);
uint8_t AppCloud_TimeReady(void);
const char *AppCloud_GetTimeIso(void);

#endif
