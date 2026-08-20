#ifndef __SERIAL_H
#define __SERIAL_H

#include "stm32f10x.h"

typedef enum
{
    SERIAL_PORT_DEBUG = 0,
    SERIAL_PORT_ESP = 1
} SerialPort;

void Serial_Init(void);
void Serial_SendChar(SerialPort port, char c);
void Serial_SendString(SerialPort port, const char *str);
uint8_t Serial_ReadByteNonBlock(SerialPort port, uint8_t *out);
int Serial_ReadLineBlocking(SerialPort port, char *buf, uint16_t maxLen);
void Serial_SetEspBaud(uint32_t baudrate);
void Serial_RxIrqHandler(SerialPort port, uint8_t data);

#endif
