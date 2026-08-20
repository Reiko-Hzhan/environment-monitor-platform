#include "app_cloud.h"

#include "Delay.h"
#include "serial.h"

#include <stdio.h>
#include <string.h>
#include <stdarg.h>

#define WIFI_SSID               "switch"
#define WIFI_PASSWORD           "001122334455"
#define MQTT_BROKER_HOST        "123.207.2.176"
#define MQTT_BROKER_PORT        1883U
#define MQTT_USER               "admin"
#define MQTT_PASSWORD           "admin123"
#define DEVICE_ID               "2044444380521811969"

typedef struct
{
    char iso[32];
    uint8_t ready;
    uint16_t msCarry;
} AppSoftClock;

static uint8_t s_mqttReady = 0;
static AppSoftClock s_clock = {"1970-01-01T00:00:00", 0, 0};

static char s_line[512];
static uint16_t s_lineLen = 0;
static AppCloudLineHandler s_lineHandler = 0;
static uint8_t s_inTransaction = 0;
static uint8_t s_pendingSubValid = 0;
static char s_pendingSubLine[512];
static char s_rspBuf[512];
static char s_topicBuf[96];
static char s_payloadBuf[384];
static char s_cmdBuf[620];
static char s_escPayloadBuf[384];

static void Debug_Printf(const char *fmt, ...);
static void ESP_DrainRx(void);
static void ESP_PrintRx(const char *cmd, const char *rsp);
static uint8_t ESP_SendAT(const char *cmd, const char *expect, uint32_t timeoutMs);
static uint8_t ESP_QueryAT(const char *cmd, char *rsp, uint16_t rspSize, uint32_t timeoutMs);
static uint8_t ESP_WaitFor(const char *expect, uint32_t timeoutMs);
static uint8_t ESP_ProbeUart(void);

static int ESP_MonthIndex(const char *mon);
static uint8_t ESP_ParseSntpTime(const char *rsp, char *out, uint16_t outSize);
static uint8_t ESP_GetRealTimeIso8601(char *out, uint16_t outSize);

static uint8_t Time_IsLeapYear(int year);
static int Time_DaysInMonth(int year, int month);
static uint8_t Time_ParseIso8601(const char *iso, int *year, int *month, int *day, int *hour, int *minute, int *second);
static void Time_FormatIso8601(char *out, uint16_t outSize, int year, int month, int day, int hour, int minute, int second);
static void Time_AddSeconds(char *iso, uint16_t outSize, int addSeconds);

static uint8_t Cloud_PublishRaw(const char *topic, const char *payload);
static uint8_t Cloud_PublishText(const char *topic, const char *payload);
static void ESP_EscapeString(const char *src, char *dst, uint16_t dstSize);
static void AppCloud_HandleRxLine(const char *line);
static void AppCloud_FeedRxChar(uint8_t ch);

static void ESP_EscapeString(const char *src, char *dst, uint16_t dstSize)
{
    uint16_t i = 0;

    while (*src && i < (uint16_t)(dstSize - 1))
    {
        if ((*src == '"' || *src == '\\') && i < (uint16_t)(dstSize - 2))
        {
            dst[i++] = '\\';
        }
        dst[i++] = *src++;
    }

    dst[i] = '\0';
}

static void AppCloud_HandleRxLine(const char *line)
{
    if (strstr(line, "MQTTDISCONNECTED") != NULL || strstr(line, "CLOSED") != NULL)
    {
        s_mqttReady = 0;
    }

    if (strstr(line, "+MQTTSUBRECV:") != NULL)
    {
        Debug_Printf("ESP RX SUB [%s]\r\n", line);

        if (!s_inTransaction && s_lineHandler != 0)
        {
            s_lineHandler(line);
        }
        else
        {
            strncpy(s_pendingSubLine, line, sizeof(s_pendingSubLine) - 1);
            s_pendingSubLine[sizeof(s_pendingSubLine) - 1] = '\0';
            s_pendingSubValid = 1;
        }
    }
}

static void AppCloud_FeedRxChar(uint8_t ch)
{
    if (ch == '\r' || ch == '\n')
    {
        if (s_lineLen > 0)
        {
            s_line[s_lineLen] = '\0';
            AppCloud_HandleRxLine(s_line);
            s_lineLen = 0;
        }
        return;
    }

    if (s_lineLen < sizeof(s_line) - 1)
    {
        s_line[s_lineLen++] = (char)ch;
    }
    else
    {
        s_lineLen = 0;
    }
}

static void Debug_Printf(const char *fmt, ...)
{
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    Serial_SendString(SERIAL_PORT_DEBUG, buf);
}

static void ESP_DrainRx(void)
{
    uint8_t c;
    while (Serial_ReadByteNonBlock(SERIAL_PORT_ESP, &c))
    {
    }
}

static void ESP_PrintRx(const char *cmd, const char *rsp)
{
    Debug_Printf("ESP TX [%s] RX [%s]\r\n", cmd, rsp);
}

static uint8_t ESP_SendAT(const char *cmd, const char *expect, uint32_t timeoutMs)
{
    uint8_t ch;
    uint16_t len = 0;
    uint32_t elapsed = 0;
    uint8_t chunk;

    s_rspBuf[0] = '\0';
    s_inTransaction = 1;
    Serial_SendString(SERIAL_PORT_ESP, cmd);
    Serial_SendString(SERIAL_PORT_ESP, "\r\n");

    while (elapsed < timeoutMs)
    {
        chunk = 0;
        while (chunk < 64 && Serial_ReadByteNonBlock(SERIAL_PORT_ESP, &ch))
        {
            chunk++;

            if (len < sizeof(s_rspBuf) - 1)
            {
                s_rspBuf[len++] = (char)ch;
                s_rspBuf[len] = '\0';
            }
            AppCloud_FeedRxChar(ch);

            if (expect != NULL && strstr(s_rspBuf, expect) != NULL)
            {
                ESP_PrintRx(cmd, s_rspBuf);
                s_inTransaction = 0;
                return 1;
            }
            if (strstr(s_rspBuf, "ERROR") != NULL || strstr(s_rspBuf, "FAIL") != NULL)
            {
                ESP_PrintRx(cmd, s_rspBuf);
                s_inTransaction = 0;
                return 0;
            }
            if (strstr(s_rspBuf, "no change") != NULL || strstr(s_rspBuf, "No change") != NULL)
            {
                ESP_PrintRx(cmd, s_rspBuf);
                s_inTransaction = 0;
                return 1;
            }
        }

        Delay_ms(1);
        elapsed++;
    }

    if (len > 0)
    {
        ESP_PrintRx(cmd, s_rspBuf);
    }
    s_inTransaction = 0;
    return 0;
}

static uint8_t ESP_QueryAT(const char *cmd, char *rsp, uint16_t rspSize, uint32_t timeoutMs)
{
    uint8_t ch;
    uint16_t len = 0;
    uint32_t elapsed = 0;
    uint8_t chunk;

    if (rspSize < 2)
    {
        return 0;
    }

    rsp[0] = '\0';
    s_rspBuf[0] = '\0';
    s_inTransaction = 1;
    Serial_SendString(SERIAL_PORT_ESP, cmd);
    Serial_SendString(SERIAL_PORT_ESP, "\r\n");

    while (elapsed < timeoutMs)
    {
        chunk = 0;
        while (chunk < 64 && Serial_ReadByteNonBlock(SERIAL_PORT_ESP, &ch))
        {
            chunk++;

            if (len < (uint16_t)(rspSize - 1))
            {
                rsp[len++] = (char)ch;
                rsp[len] = '\0';
            }
            if (strlen(s_rspBuf) < sizeof(s_rspBuf) - 2)
            {
                size_t n = strlen(s_rspBuf);
                s_rspBuf[n] = (char)ch;
                s_rspBuf[n + 1] = '\0';
            }
            AppCloud_FeedRxChar(ch);

            if (strstr(rsp, "ERROR") != NULL || strstr(rsp, "FAIL") != NULL)
            {
                ESP_PrintRx(cmd, rsp);
                s_inTransaction = 0;
                return 0;
            }
            if (strstr(rsp, "OK") != NULL)
            {
                ESP_PrintRx(cmd, rsp);
                s_inTransaction = 0;
                return 1;
            }
        }

        Delay_ms(1);
        elapsed++;
    }

    if (len > 0)
    {
        ESP_PrintRx(cmd, rsp);
    }
    s_inTransaction = 0;
    return 0;
}

static uint8_t ESP_WaitFor(const char *expect, uint32_t timeoutMs)
{
    uint8_t ch;
    uint16_t len = 0;
    uint32_t elapsed = 0;
    uint8_t chunk;

    s_rspBuf[0] = '\0';
    s_inTransaction = 1;
    while (elapsed < timeoutMs)
    {
        chunk = 0;
        while (chunk < 64 && Serial_ReadByteNonBlock(SERIAL_PORT_ESP, &ch))
        {
            chunk++;

            if (len < sizeof(s_rspBuf) - 1)
            {
                s_rspBuf[len++] = (char)ch;
                s_rspBuf[len] = '\0';
            }
            AppCloud_FeedRxChar(ch);

            if (strstr(s_rspBuf, expect) != NULL)
            {
                s_inTransaction = 0;
                return 1;
            }
            if (strstr(s_rspBuf, "ERROR") != NULL || strstr(s_rspBuf, "FAIL") != NULL)
            {
                s_inTransaction = 0;
                return 0;
            }
        }

        Delay_ms(1);
        elapsed++;
    }

    s_inTransaction = 0;
    return 0;
}

static uint8_t ESP_ProbeUart(void)
{
    uint8_t retry;

    Serial_SetEspBaud(115200UL);
    Delay_ms(1200);

    for (retry = 0; retry < 5; retry++)
    {
        if (ESP_SendAT("AT", "OK", 1000))
        {
            return 1;
        }
        Delay_ms(300);
    }

    return 0;
}

static int ESP_MonthIndex(const char *mon)
{
    static const char *months[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    int i;
    for (i = 0; i < 12; i++)
    {
        if (strncmp(mon, months[i], 3) == 0)
        {
            return i + 1;
        }
    }
    return 0;
}

static uint8_t ESP_ParseSntpTime(const char *rsp, char *out, uint16_t outSize)
{
    const char *p;
    char week[4];
    char mon[4];
    int day = 0;
    int hour = 0;
    int minute = 0;
    int second = 0;
    int year = 0;
    int month = 0;

    if (outSize < 20)
    {
        return 0;
    }

    p = strstr(rsp, "+CIPSNTPTIME:");
    if (p == NULL)
    {
        return 0;
    }

    p += strlen("+CIPSNTPTIME:");
    if (sscanf(p, "%3s %3s %d %d:%d:%d %d", week, mon, &day, &hour, &minute, &second, &year) != 7)
    {
        return 0;
    }

    month = ESP_MonthIndex(mon);
    if (month <= 0 || year < 2020)
    {
        return 0;
    }

    snprintf(out, outSize, "%04d-%02d-%02dT%02d:%02d:%02d", year, month, day, hour, minute, second);
    out[outSize - 1] = '\0';
    return 1;
}

static uint8_t ESP_GetRealTimeIso8601(char *out, uint16_t outSize)
{
    char rsp[256];

    if (!ESP_QueryAT("AT+CIPSNTPTIME?", rsp, sizeof(rsp), 4000))
    {
        return 0;
    }

    return ESP_ParseSntpTime(rsp, out, outSize);
}

static uint8_t Time_IsLeapYear(int year)
{
    return (uint8_t)(((year % 4 == 0) && (year % 100 != 0)) || (year % 400 == 0));
}

static int Time_DaysInMonth(int year, int month)
{
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    if (month == 2 && Time_IsLeapYear(year))
    {
        return 29;
    }

    return days[month - 1];
}

static uint8_t Time_ParseIso8601(const char *iso, int *year, int *month, int *day, int *hour, int *minute, int *second)
{
    if (sscanf(iso, "%d-%d-%dT%d:%d:%d", year, month, day, hour, minute, second) != 6)
    {
        return 0;
    }
    return 1;
}

static void Time_FormatIso8601(char *out, uint16_t outSize, int year, int month, int day, int hour, int minute, int second)
{
    snprintf(out, outSize, "%04d-%02d-%02dT%02d:%02d:%02d", year, month, day, hour, minute, second);
    out[outSize - 1] = '\0';
}

static void Time_AddSeconds(char *iso, uint16_t outSize, int addSeconds)
{
    int year;
    int month;
    int day;
    int hour;
    int minute;
    int second;

    if (!Time_ParseIso8601(iso, &year, &month, &day, &hour, &minute, &second))
    {
        return;
    }

    second += addSeconds;
    while (second >= 60)
    {
        second -= 60;
        minute++;
    }
    while (minute >= 60)
    {
        minute -= 60;
        hour++;
    }
    while (hour >= 24)
    {
        hour -= 24;
        day++;
    }
    while (day > Time_DaysInMonth(year, month))
    {
        day -= Time_DaysInMonth(year, month);
        month++;
        if (month > 12)
        {
            month = 1;
            year++;
        }
    }

    Time_FormatIso8601(iso, outSize, year, month, day, hour, minute, second);
}

void AppCloud_Init(void)
{
    s_mqttReady = 0;
    s_clock.ready = 0;
    s_clock.msCarry = 0;
    strncpy(s_clock.iso, "1970-01-01T00:00:00", sizeof(s_clock.iso) - 1);
    s_clock.iso[sizeof(s_clock.iso) - 1] = '\0';
    s_lineLen = 0;
    s_lineHandler = 0;
    s_inTransaction = 0;
    s_pendingSubValid = 0;
}

uint8_t AppCloud_Connect(void)
{
    char cmd[256];
    char topicCmdControl[96];
    char topicCmdDisplay[96];

    if (!ESP_ProbeUart())
    {
        s_mqttReady = 0;
        return 0;
    }

    ESP_SendAT("ATE0", "OK", 1000);
    ESP_SendAT("AT+CWMODE=1", "OK", 1000);

    snprintf(cmd, sizeof(cmd), "AT+CWJAP=\"%s\",\"%s\"", WIFI_SSID, WIFI_PASSWORD);
    if (!ESP_SendAT(cmd, "OK", 20000))
    {
        s_mqttReady = 0;
        return 0;
    }

    ESP_SendAT("AT+MQTTCLEAN=0", "OK", 3000);

    snprintf(cmd, sizeof(cmd), "AT+MQTTUSERCFG=0,1,\"%s\",\"%s\",\"%s\",0,0,\"\"",
             DEVICE_ID, MQTT_USER, MQTT_PASSWORD);
    if (!ESP_SendAT(cmd, "OK", 5000))
    {
        snprintf(cmd, sizeof(cmd), "AT+MQTTUSERCFG=0,1,\"%s\",\"%s\",\"%s\",0,0",
                 DEVICE_ID, MQTT_USER, MQTT_PASSWORD);
        if (!ESP_SendAT(cmd, "OK", 5000))
        {
            s_mqttReady = 0;
            return 0;
        }
    }

    snprintf(cmd, sizeof(cmd), "AT+MQTTCONN=0,\"%s\",%u,0", MQTT_BROKER_HOST, MQTT_BROKER_PORT);
    if (!ESP_SendAT(cmd, "OK", 10000))
    {
        s_mqttReady = 0;
        return 0;
    }

    snprintf(topicCmdControl, sizeof(topicCmdControl), "iot/device/%s/command/control", DEVICE_ID);
    snprintf(topicCmdDisplay, sizeof(topicCmdDisplay), "iot/device/%s/command/display", DEVICE_ID);

    snprintf(cmd, sizeof(cmd), "AT+MQTTSUB=0,\"%s\",1", topicCmdControl);
    if (!ESP_SendAT(cmd, "OK", 3000))
    {
        s_mqttReady = 0;
        return 0;
    }

    snprintf(cmd, sizeof(cmd), "AT+MQTTSUB=0,\"%s\",1", topicCmdDisplay);
    if (!ESP_SendAT(cmd, "OK", 3000))
    {
        s_mqttReady = 0;
        return 0;
    }

    ESP_SendAT("AT+CIPSNTPCFG=1,8,\"cn.ntp.org.cn\",\"ntp.sjtu.edu.cn\"", "OK", 3000);
    ESP_SendAT("AT+CIPSNTPINTV=3600", "OK", 3000);

    s_mqttReady = 1;
    return 1;
}

void AppCloud_PollIncoming(AppCloudLineHandler handler)
{
    uint8_t ch;
    uint16_t processed = 0;

    s_lineHandler = handler;

    while (processed < 128 && Serial_ReadByteNonBlock(SERIAL_PORT_ESP, &ch))
    {
        AppCloud_FeedRxChar(ch);
        processed++;
    }

    if (!s_inTransaction && s_pendingSubValid && s_lineHandler != 0)
    {
        s_lineHandler(s_pendingSubLine);
        s_pendingSubValid = 0;
    }
}

static uint8_t Cloud_PublishRaw(const char *topic, const char *payload)
{
    uint16_t payloadLen = (uint16_t)strlen(payload);

    snprintf(s_cmdBuf, sizeof(s_cmdBuf), "AT+MQTTPUBRAW=0,\"%s\",%u,0,0", topic, payloadLen);
    if (!ESP_SendAT(s_cmdBuf, ">", 4000))
    {
        return 0;
    }

    Debug_Printf("MQTT RAW SEND topic=%s len=%u\r\n", topic, payloadLen);
    Serial_SendString(SERIAL_PORT_ESP, payload);

    /* Non-blocking publish path: some ESP-AT builds do not provide a stable
       publish completion token for MQTTPUBRAW, so waiting here may stall loop.
       We only require successful prompt '>' and payload write. */
    Debug_Printf("MQTT RAW SENT topic=%s\r\n", topic);
    return 1;
}

static uint8_t Cloud_PublishText(const char *topic, const char *payload)
{
    ESP_EscapeString(payload, s_escPayloadBuf, sizeof(s_escPayloadBuf));
    snprintf(s_cmdBuf, sizeof(s_cmdBuf), "AT+MQTTPUB=0,\"%s\",\"%s\",0,0", topic, s_escPayloadBuf);

    if (!ESP_SendAT(s_cmdBuf, "OK", 5000))
    {
        return 0;
    }

    return 1;
}

uint8_t AppCloud_PublishRegister(void)
{
    snprintf(s_topicBuf, sizeof(s_topicBuf), "iot/device/%s/register", DEVICE_ID);
    snprintf(s_payloadBuf, sizeof(s_payloadBuf),
             "{\"deviceId\":\"%s\",\"firmwareVersion\":\"2.1.0\",\"hardwareVersion\":\"single-board\"}",
             DEVICE_ID);

    return Cloud_PublishRaw(s_topicBuf, s_payloadBuf);
}

uint8_t AppCloud_PublishStatus(uint8_t status)
{
    snprintf(s_topicBuf, sizeof(s_topicBuf), "iot/device/%s/status", DEVICE_ID);
    snprintf(s_payloadBuf, sizeof(s_payloadBuf), "{\"status\":%u}", status ? 1U : 0U);
    return Cloud_PublishText(s_topicBuf, s_payloadBuf);
}

uint8_t AppCloud_PublishData(const AppSensorData *data)
{
    const char *ts;

    ts = s_clock.ready ? s_clock.iso : "1970-01-01T00:00:00";

    snprintf(s_topicBuf, sizeof(s_topicBuf), "iot/device/%s/data", DEVICE_ID);
    snprintf(s_payloadBuf, sizeof(s_payloadBuf),
             "{\"collectTime\":\"%s\",\"data\":{\"air_temperature\":%u,\"air_humidity\":%u,\"smoke\":%u,\"air_quality\":%u,\"flame\":%u}}",
             ts, data->temperature, data->humidity, data->mq2, data->mq135, data->flame);

    return Cloud_PublishRaw(s_topicBuf, s_payloadBuf);
}

uint8_t AppCloud_PublishAck(int commandId, const char *result, const char *message)
{
    snprintf(s_topicBuf, sizeof(s_topicBuf), "iot/device/%s/ack", DEVICE_ID);
    snprintf(s_payloadBuf, sizeof(s_payloadBuf),
             "{\"commandId\":%d,\"result\":\"%s\",\"message\":\"%s\"}",
             commandId, result, message);

    return Cloud_PublishRaw(s_topicBuf, s_payloadBuf);
}

void AppCloud_Tick(uint16_t addMs)
{
    if (!s_clock.ready)
    {
        return;
    }

    s_clock.msCarry = (uint16_t)(s_clock.msCarry + addMs);
    while (s_clock.msCarry >= 1000U)
    {
        s_clock.msCarry = (uint16_t)(s_clock.msCarry - 1000U);
        Time_AddSeconds(s_clock.iso, sizeof(s_clock.iso), 1);
    }
}

void AppCloud_TrySyncTime(void)
{
    if (!s_mqttReady)
    {
        return;
    }

    if (ESP_GetRealTimeIso8601(s_clock.iso, sizeof(s_clock.iso)))
    {
        s_clock.ready = 1;
        s_clock.msCarry = 0;
        Debug_Printf("Time synced: %s\r\n", s_clock.iso);
    }
}

uint8_t AppCloud_IsReady(void)
{
    return s_mqttReady;
}

uint8_t AppCloud_TimeReady(void)
{
    return s_clock.ready;
}

const char *AppCloud_GetTimeIso(void)
{
    return s_clock.iso;
}
