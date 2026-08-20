#include "app_sensor.h"

#include "adc.h"
#include "dht11.h"
#include "ir.h"
#include "mq2.h"
#include "mq135.h"
#include "relay.h"
#include "OLED.h"

#include <stdio.h>
#include <string.h>

static void OLED_ShowFixedLine(uint8_t line, const char *text)
{
    char buf[17];
    uint8_t i;

    for (i = 0; i < 16; i++)
    {
        if (text[i] == '\0')
        {
            break;
        }
        buf[i] = text[i];
    }
    while (i < 16)
    {
        buf[i++] = ' ';
    }
    buf[16] = '\0';

    OLED_ShowString(line, 1, buf);
}

void AppSensor_Init(void)
{
    OLED_Init();
    OLED_Clear();

    ADC_Common_Init();
    DHT11_Init();
    IR_Init();
    MQ2_Init();
    MQ135_Init();
    Relay_Init();
}

void AppSensor_Sample(AppSensorData *out)
{
    uint8_t t = 0;
    uint8_t h = 0;

    out->dhtOk = (DHT11_Read_Data(&t, &h) == 0U) ? 1U : 0U;
    if (out->dhtOk)
    {
        out->temperature = t;
        out->humidity = h;
    }

    out->flame = IR_GetFire();
    out->mq2 = MQ2_GetData();
    out->mq135 = (uint16_t)MQ135_GetData_PPM();
}

void AppSensor_Display(const AppSensorData *data, uint8_t netReady)
{
    char line[24];

    snprintf(line, sizeof(line), "T:%2u H:%2u%%", data->temperature, data->humidity);
    OLED_ShowFixedLine(1, line);

    snprintf(line, sizeof(line), "SMK:%4u AQ:%3u", data->mq2, data->mq135);
    OLED_ShowFixedLine(2, line);

    snprintf(line, sizeof(line), "FLM:%s %s", data->flame ? "ON" : "OFF", netReady ? "NET" : "OFF");
    OLED_ShowFixedLine(3, line);

    snprintf(line, sizeof(line), "F:%u P:%u", Relay_GetFanState(), Relay_GetPumpState());
    OLED_ShowFixedLine(4, line);
}
