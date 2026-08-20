#ifndef APP_COMMAND_H
#define APP_COMMAND_H

#include "stm32f10x.h"

typedef uint8_t (*AppCommandAckFn)(int commandId, const char *result, const char *message);

void AppCommand_HandleLine(const char *line, AppCommandAckFn ackFn);

#endif
