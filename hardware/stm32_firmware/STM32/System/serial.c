#include "serial.h"
#include "misc.h"

#define SERIAL_RX_BUF_SIZE              256

#define DEBUG_USART                     USART1
#define DEBUG_USART_CLK                 RCC_APB2Periph_USART1
#define DEBUG_USART_GPIO_CLK            RCC_APB2Periph_GPIOA
#define DEBUG_USART_TX_PIN              GPIO_Pin_9
#define DEBUG_USART_RX_PIN              GPIO_Pin_10

#define ESP_USART                       USART2
#define ESP_USART_CLK                   RCC_APB1Periph_USART2
#define ESP_USART_GPIO_CLK              RCC_APB2Periph_GPIOA
#define ESP_USART_TX_PIN                GPIO_Pin_2
#define ESP_USART_RX_PIN                GPIO_Pin_3

static volatile uint8_t s_rxBuf[2][SERIAL_RX_BUF_SIZE];
static volatile uint16_t s_rxHead[2];
static volatile uint16_t s_rxTail[2];

static void Serial_ConfigIrq(void)
{
    NVIC_InitTypeDef nvic;

    nvic.NVIC_IRQChannelPreemptionPriority = 1;
    nvic.NVIC_IRQChannelSubPriority = 1;
    nvic.NVIC_IRQChannelCmd = ENABLE;

    nvic.NVIC_IRQChannel = USART1_IRQn;
    NVIC_Init(&nvic);

    nvic.NVIC_IRQChannel = USART2_IRQn;
    NVIC_Init(&nvic);
}

static void Serial_RxPush(SerialPort port, uint8_t data)
{
    uint16_t next = (uint16_t)((s_rxHead[port] + 1U) % SERIAL_RX_BUF_SIZE);
    if (next != s_rxTail[port])
    {
        s_rxBuf[port][s_rxHead[port]] = data;
        s_rxHead[port] = next;
    }
}

static uint8_t Serial_RxPop(SerialPort port, uint8_t *out)
{
    if (s_rxTail[port] == s_rxHead[port])
    {
        return 0;
    }

    *out = s_rxBuf[port][s_rxTail[port]];
    s_rxTail[port] = (uint16_t)((s_rxTail[port] + 1U) % SERIAL_RX_BUF_SIZE);
    return 1;
}

static void Serial_InitUart(USART_TypeDef *uart, uint32_t baudrate)
{
    USART_InitTypeDef usart;

    usart.USART_BaudRate = baudrate;
    usart.USART_WordLength = USART_WordLength_8b;
    usart.USART_StopBits = USART_StopBits_1;
    usart.USART_Parity = USART_Parity_No;
    usart.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    usart.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(uart, &usart);
    USART_Cmd(uart, ENABLE);
}

static USART_TypeDef *Serial_GetUart(SerialPort port)
{
    if (port == SERIAL_PORT_ESP)
    {
        return ESP_USART;
    }
    return DEBUG_USART;
}

void Serial_Init(void)
{
    GPIO_InitTypeDef gpio;
    USART_InitTypeDef usart;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO | DEBUG_USART_GPIO_CLK | ESP_USART_GPIO_CLK, ENABLE);
    RCC_APB2PeriphClockCmd(DEBUG_USART_CLK, ENABLE);
    RCC_APB1PeriphClockCmd(ESP_USART_CLK, ENABLE);

    gpio.GPIO_Pin = DEBUG_USART_TX_PIN;
    gpio.GPIO_Mode = GPIO_Mode_AF_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &gpio);

    gpio.GPIO_Pin = DEBUG_USART_RX_PIN;
    gpio.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &gpio);

    usart.USART_BaudRate = 115200;
    usart.USART_WordLength = USART_WordLength_8b;
    usart.USART_StopBits = USART_StopBits_1;
    usart.USART_Parity = USART_Parity_No;
    usart.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    usart.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(DEBUG_USART, &usart);
    USART_ITConfig(DEBUG_USART, USART_IT_RXNE, ENABLE);
    USART_Cmd(DEBUG_USART, ENABLE);

    gpio.GPIO_Pin = ESP_USART_TX_PIN;
    gpio.GPIO_Mode = GPIO_Mode_AF_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &gpio);

    gpio.GPIO_Pin = ESP_USART_RX_PIN;
    gpio.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &gpio);

    Serial_InitUart(ESP_USART, 115200);
    USART_ITConfig(ESP_USART, USART_IT_RXNE, ENABLE);

    Serial_ConfigIrq();
}

void Serial_SendChar(SerialPort port, char c)
{
    USART_TypeDef *uart = Serial_GetUart(port);
    USART_SendData(uart, (uint16_t)c);
    while (USART_GetFlagStatus(uart, USART_FLAG_TXE) == RESET)
    {
    }
}

void Serial_SendString(SerialPort port, const char *str)
{
    while (*str)
    {
        Serial_SendChar(port, *str++);
    }
}

uint8_t Serial_ReadByteNonBlock(SerialPort port, uint8_t *out)
{
    return Serial_RxPop(port, out);
}

int Serial_ReadLineBlocking(SerialPort port, char *buf, uint16_t maxLen)
{
    uint16_t i = 0;
    uint8_t c;

    if (maxLen < 2)
    {
        return 0;
    }

    while (1)
    {
        while (!Serial_ReadByteNonBlock(port, &c))
        {
        }

        if (c == '\r' || c == '\n')
        {
            Serial_SendString(port, "\r\n");
            break;
        }

        if (c == 0x08 || c == 0x7F)
        {
            if (i > 0)
            {
                i--;
                Serial_SendString(port, "\b \b");
            }
            continue;
        }

        if (i < (uint16_t)(maxLen - 1))
        {
            buf[i++] = (char)c;
            Serial_SendChar(port, (char)c);
        }
    }

    buf[i] = '\0';
    return (int)i;
}

void Serial_SetEspBaud(uint32_t baudrate)
{
    USART_Cmd(ESP_USART, DISABLE);
    Serial_InitUart(ESP_USART, baudrate);
    USART_ITConfig(ESP_USART, USART_IT_RXNE, ENABLE);
}

void Serial_RxIrqHandler(SerialPort port, uint8_t data)
{
    Serial_RxPush(port, data);
}
