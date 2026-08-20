#include "app_command.h"

#include "relay.h"
#include "serial.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>

static int s_lastCommandId = -1;

static void Debug_Printf(const char *fmt, ...)
{
    char buf[192];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    Serial_SendString(SERIAL_PORT_DEBUG, buf);
}

static uint8_t Json_GetInt(const char *src, const char *key, int *outValue)
{
    char pattern[40];
    char *pos;

    snprintf(pattern, sizeof(pattern), "\"%s\":", key);
    pos = strstr((char *)src, pattern);
    if (pos == 0)
    {
        return 0;
    }

    pos += strlen(pattern);
    *outValue = atoi(pos);
    return 1;
}

static uint8_t Json_GetString(const char *src, const char *key, char *out, uint16_t outSize)
{
    char pattern[40];
    char *pos;
    char *end;
    uint16_t n;

    if (outSize < 2)
    {
        return 0;
    }

    snprintf(pattern, sizeof(pattern), "\"%s\":\"", key);
    pos = strstr((char *)src, pattern);
    if (pos == 0)
    {
        out[0] = '\0';
        return 0;
    }

    pos += strlen(pattern);
    end = strchr(pos, '"');
    if (end == 0)
    {
        out[0] = '\0';
        return 0;
    }

    n = (uint16_t)(end - pos);
    if (n >= outSize)
    {
        n = (uint16_t)(outSize - 1);
    }

    memcpy(out, pos, n);
    out[n] = '\0';
    return 1;
}

static uint8_t Execute_Command(const char *type, const char *value, char *msg, uint16_t msgSize)
{
    uint8_t supported = 0;

    if (strcmp(type, "fan") == 0 || strcmp(type, "pump") == 0)
    {
        supported = 1;
        Relay_SetByType(type, value);
    }

    if (supported)
    {
        strncpy(msg, "ok", msgSize - 1);
        msg[msgSize - 1] = '\0';
        return 1;
    }

    strncpy(msg, "unsupported actuator", msgSize - 1);
    msg[msgSize - 1] = '\0';
    return 0;
}

void AppCommand_HandleLine(const char *line, AppCommandAckFn ackFn)
{
    const char *jsonStart;
    const char *jsonEnd;
    char json[256];
    uint16_t len;
    int commandId = 0;
    char type[24];
    char value[24];
    char execMsg[48];

    if (strstr(line, "+MQTTSUBRECV:") == 0)
    {
        return;
    }

    jsonStart = strchr(line, '{');
    jsonEnd = strrchr(line, '}');
    if (jsonStart == 0 || jsonEnd == 0 || jsonEnd <= jsonStart)
    {
        return;
    }

    len = (uint16_t)(jsonEnd - jsonStart + 1U);
    if (len >= sizeof(json))
    {
        len = sizeof(json) - 1;
    }

    memcpy(json, jsonStart, len);
    json[len] = '\0';

    if (!Json_GetInt(json, "commandId", &commandId))
    {
        return;
    }

    Json_GetString(json, "type", type, sizeof(type));
    Json_GetString(json, "value", value, sizeof(value));

    if (commandId <= 0 || type[0] == '\0')
    {
        return;
    }

    if (commandId == s_lastCommandId)
    {
        Debug_Printf("CMD duplicate ignored id=%d\r\n", commandId);
        if (ackFn != 0)
        {
            ackFn(commandId, "done", "duplicate ignored");
        }
        return;
    }

    s_lastCommandId = commandId;

    Debug_Printf("CMD recv id=%d type=%s value=%s\r\n", commandId, type, value[0] ? value : "");

    if (ackFn != 0)
    {
        ackFn(commandId, "accepted", "received");
    }

    if (Execute_Command(type, value, execMsg, sizeof(execMsg)))
    {
        Debug_Printf("CMD done id=%d fan=%u pump=%u\r\n", commandId, Relay_GetFanState(), Relay_GetPumpState());
        if (ackFn != 0)
        {
            ackFn(commandId, "done", execMsg);
        }
    }
    else
    {
        Debug_Printf("CMD failed id=%d reason=%s\r\n", commandId, execMsg);
        if (ackFn != 0)
        {
            ackFn(commandId, "failed", execMsg);
        }
    }
}
