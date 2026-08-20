#ifndef APP_SENSOR_H
#define APP_SENSOR_H

#include "stm32f10x.h"

typedef struct
{
    uint8_t temperature;
    uint8_t humidity;
    uint8_t dhtOk;
    uint8_t flame;
    uint16_t mq2;
    uint16_t mq135;
} AppSensorData;

void AppSensor_Init(void);
void AppSensor_Sample(AppSensorData *out);
void AppSensor_Display(const AppSensorData *data, uint8_t netReady);

#endif
