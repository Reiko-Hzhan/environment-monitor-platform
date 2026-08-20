#include "stm32f10x.h"
#include "Delay.h"
#include "serial.h"

#include "app_sensor.h"
#include "app_cloud.h"
#include "app_command.h"

#include <stdio.h>
#include <stdarg.h>

#define SENSOR_REFRESH_INTERVAL_MS      1000UL
#define MQTT_PUBLISH_INTERVAL_MS        5000UL
#define STATUS_HEARTBEAT_INTERVAL_MS    15000UL
#define RECONNECT_INTERVAL_MS           5000UL
#define TIME_SYNC_RETRY_MS              10000UL

static void Debug_Printf(const char *fmt, ...);
static void OnCloudLine(const char *line);

static void Debug_Printf(const char *fmt, ...)
{
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    Serial_SendString(SERIAL_PORT_DEBUG, buf);
}

static void OnCloudLine(const char *line)
{
    AppCommand_HandleLine(line, AppCloud_PublishAck);
}

int main(void)
{
    AppSensorData sensor;

    uint32_t publishMs = 0;
    uint32_t statusMs = 0;
    uint32_t sensorMs = 0;
    uint32_t reconnectMs = 0;
    uint32_t timeSyncRetryMs = 0;
    uint32_t aliveMs = 0;

    Serial_Init();
    AppSensor_Init();
    AppCloud_Init();

    Debug_Printf("Single-board firmware boot\r\n");

    AppSensor_Sample(&sensor);
    AppSensor_Display(&sensor, 0);

    if (AppCloud_Connect())
    {
        AppCloud_TrySyncTime();
        AppCloud_PublishRegister();
        AppCloud_PublishStatus(1);
    }

    while (1)
    {
        AppCloud_PollIncoming(OnCloudLine);

        if (sensorMs >= SENSOR_REFRESH_INTERVAL_MS)
        {
            AppSensor_Sample(&sensor);
            AppSensor_Display(&sensor, AppCloud_IsReady());
            sensorMs = 0;
        }

        if (!AppCloud_IsReady())
        {
            if (reconnectMs >= RECONNECT_INTERVAL_MS)
            {
                Debug_Printf("Reconnecting WiFi/MQTT...\r\n");
                if (AppCloud_Connect())
                {
                    AppCloud_TrySyncTime();
                    AppCloud_PublishRegister();
                    AppCloud_PublishStatus(1);
                }
                reconnectMs = 0;
            }
        }
        else
        {
            if (!AppCloud_TimeReady())
            {
                if (timeSyncRetryMs >= TIME_SYNC_RETRY_MS)
                {
                    AppCloud_TrySyncTime();
                    timeSyncRetryMs = 0;
                }
            }

            if (publishMs >= MQTT_PUBLISH_INTERVAL_MS)
            {
                AppCloud_PublishData(&sensor);
                publishMs = 0;
            }

            if (statusMs >= STATUS_HEARTBEAT_INTERVAL_MS)
            {
                AppCloud_PublishStatus(1);
                statusMs = 0;
            }
        }

        Delay_ms(100);
        AppCloud_Tick(100);

        publishMs += 100;
        statusMs += 100;
        sensorMs += 100;
        reconnectMs += 100;
        timeSyncRetryMs += 100;
        aliveMs += 100;

        if (aliveMs >= 5000U)
        {
            Debug_Printf("alive net=%u t=%s\r\n", AppCloud_IsReady(), AppCloud_GetTimeIso());
            aliveMs = 0;
        }
    }
}
