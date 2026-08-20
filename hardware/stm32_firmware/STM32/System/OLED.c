#include "stm32f10x.h" 
#include "OLED_Font.h" 
#include "Delay.h" 

/* 引脚配置宏定义 - 用于简化GPIO操作 */
#define OLED_W_SCL(x)        GPIO_WriteBit(GPIOB, GPIO_Pin_8, (BitAction)(x))
#define OLED_W_SDA(x)        GPIO_WriteBit(GPIOB, GPIO_Pin_9, (BitAction)(x))

/* 
 * @brief  软件I2C引脚初始化
 * @param  无
 * @retval 无
 * @note   配置PB8(SCL)和PB9(SDA)为开漏输出模式
 *         开漏输出便于实现I2C总线的线与逻辑
 */
void OLED_I2C_Init(void)
{
    /* 使能GPIOB时钟和复用功能时钟 */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB | RCC_APB2Periph_AFIO, ENABLE);
    
    GPIO_InitTypeDef GPIO_InitStructure;
    
    // 配置SCL引脚(PB8)为开漏输出
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD;  // 开漏输出
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz; // 50MHz速度
    GPIO_Init(GPIOB, &GPIO_InitStructure);
    
    // 配置SDA引脚(PB9)同样为开漏输出
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;
    GPIO_Init(GPIOB, &GPIO_InitStructure);
    
    /* 初始状态：SCL和SDA都置高，总线空闲 */
    OLED_W_SCL(1);
    OLED_W_SDA(1);
}

/**
  * @brief  I2C起始信号
  * @note   在SCL为高电平时，SDA从高到低的变化表示起始信号
  */
void OLED_I2C_Start(void)
{
    OLED_W_SDA(1);   // 确保SDA为高
    OLED_W_SCL(1);   // 确保SCL为高
    OLED_W_SDA(0);   // SDA拉低，产生起始条件
    OLED_W_SCL(0);   // SCL拉低，准备数据传输
}

/**
  * @brief  I2C停止信号
  * @note   在SCL为高电平时，SDA从低到高的变化表示停止信号
  */
void OLED_I2C_Stop(void)
{
    OLED_W_SDA(0);   // 确保SDA为低
    OLED_W_SCL(1);   // SCL拉高
    OLED_W_SDA(1);   // SDA拉高，产生停止条件
}

/**
  * @brief  I2C发送一个字节
  * @param  Byte 要发送的一个字节
  * @note   从高位(MSB)开始发送，每发送一位产生一个时钟脉冲
  *         发送完8位后不等待ACK应答（硬件I2C需要等待，但软件模拟简化了）
  */
void OLED_I2C_SendByte(uint8_t Byte)
{
    uint8_t i;
    /* 循环发送8位数据 */
    for (i = 0; i < 8; i++)
    {
        /* 设置SDA为要发送的位值，!!操作确保结果为0或1 */
        OLED_W_SDA(!!(Byte & (0x80 >> i)));
        OLED_W_SCL(1);          // 拉高SCL，数据被OLED读取
        Delay_us(2);            // 保持SCL高电平，确保数据稳定
        OLED_W_SCL(0);          // 拉低SCL，准备发送下一位
        Delay_us(2);
    }
    /* 第9个时钟脉冲（用于ACK应答），这里简化处理 */
    OLED_W_SCL(1);
    Delay_us(2);
    OLED_W_SCL(0);
}

/**
  * @brief  OLED写命令
  * @param  Command 要写入的命令
  * @note   发送起始信号->发送设备地址(0x78)->发送控制字节(0x00表示写命令)->发送命令->停止信号
  */
void OLED_WriteCommand(uint8_t Command)
{
    OLED_I2C_Start();
    OLED_I2C_SendByte(0x78);    // OLED设备地址（7位地址0x3C左移1位）
    OLED_I2C_SendByte(0x00);    // 控制字节：0x00表示写入命令
    OLED_I2C_SendByte(Command); // 发送命令
    OLED_I2C_Stop();
}

/**
  * @brief  OLED写数据
  * @param  Data 要写入的数据
  * @note   发送起始信号->发送设备地址(0x78)->发送控制字节(0x40表示写数据)->发送数据->停止信号
  */
void OLED_WriteData(uint8_t Data)
{
    OLED_I2C_Start();
    OLED_I2C_SendByte(0x78);    // OLED设备地址
    OLED_I2C_SendByte(0x40);    // 控制字节：0x40表示写入数据
    OLED_I2C_SendByte(Data);    // 发送数据
    OLED_I2C_Stop();
}

/**
  * @brief  OLED设置光标位置
  * @param  Y 页地址（0~7），每页8行像素，共64像素/8=8页
  * @param  X 列地址（0~127），共128列
  * @note   OLED内部按页组织显示，每页8行
  */
void OLED_SetCursor(uint8_t Y, uint8_t X)
{
    OLED_WriteCommand(0xB0 | Y);                    // 设置页地址（Y坐标）
    OLED_WriteCommand(0x10 | ((X & 0xF0) >> 4));    // 设置列地址高4位
    OLED_WriteCommand(0x00 | (X & 0x0F));           // 设置列地址低4位
}

/**
  * @brief  OLED清屏
  * @note   将整个显示缓冲区写0，实现清屏效果
  */
void OLED_Clear(void)
{  
    uint8_t i, j;
    /* 遍历所有8页（0~7） */
    for (j = 0; j < 8; j++)
    {
        OLED_SetCursor(j, 0);        // 设置到第j页，第0列
        /* 每页128列全部写0 */
        for(i = 0; i < 128; i++)
        {
            OLED_WriteData(0x00);    // 写入0，熄灭所有像素
        }
    }
}

/**
  * @brief  OLED显示一个字符（8x16点阵）
  * @param  Line 行位置，范围：1~4（因为128x64屏用8x16字体可显示4行）
  * @param  Column 列位置，范围：1~16（每行显示16个字符）
  * @param  Char 要显示的ASCII字符
  * @note   每个字符16字节，分上下两部分显示（每部分8字节）
  */
void OLED_ShowChar(uint8_t Line, uint8_t Column, char Char)
{      
    uint8_t i;
    /* 设置光标到字符上半部分位置 */
    OLED_SetCursor((Line - 1) * 2, (Column - 1) * 8);
    /* 显示字符上半部分（前8字节） */
    for (i = 0; i < 8; i++)
    {
        OLED_WriteData(OLED_F8x16[Char - ' '][i]); // 从字库获取点阵数据
    }
    
    /* 设置光标到字符下半部分位置 */
    OLED_SetCursor((Line - 1) * 2 + 1, (Column - 1) * 8);
    /* 显示字符下半部分（后8字节） */
    for (i = 0; i < 8; i++)
    {
        OLED_WriteData(OLED_F8x16[Char - ' '][i + 8]); // 获取点阵数据后8字节
    }
}

/**
  * @brief  OLED显示字符串
  * @param  Line 起始行位置，范围：1~4
  * @param  Column 起始列位置，范围：1~16
  * @param  String 要显示的字符串（以'\0'结尾）
  */
void OLED_ShowString(uint8_t Line, uint8_t Column, char *String)
{
    uint8_t i;
    /* 循环显示每个字符，直到遇到字符串结束符'\0' */
    for (i = 0; String[i] != '\0'; i++)
    {
        OLED_ShowChar(Line, Column + i, String[i]);
    }
}

/**
  * @brief  幂运算函数（用于数字显示）
  * @param  X 底数
  * @param  Y 指数
  * @retval X的Y次方结果
  * @note   用于提取数字的各个位（十进制、十六进制、二进制）
  */
uint32_t OLED_Pow(uint32_t X, uint32_t Y)
{
    uint32_t Result = 1;
    while (Y--)
    {
        Result *= X;
    }
    return Result;
}

/**
  * @brief  OLED显示无符号十进制数字
  * @param  Line 起始行位置，范围：1~4
  * @param  Column 起始列位置，范围：1~16
  * @param  Number 要显示的数字，范围：0~4294967295
  * @param  Length 要显示数字的长度（如123显示3位）
  * @note   右对齐显示，不足长度时前面不补0（显示为空格？实际显示前面为空白）
  */
void OLED_ShowNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length)
{
    uint8_t i;
    for (i = 0; i < Length; i++)                            
    {
        /* 提取数字的每一位并显示 */
        OLED_ShowChar(Line, Column + i, 
                     Number / OLED_Pow(10, Length - i - 1) % 10 + '0');
    }
}

/**
  * @brief  OLED显示有符号十进制数字
  * @param  Line 起始行位置，范围：1~4
  * @param  Column 起始列位置，范围：1~16
  * @param  Number 要显示的数字，范围：-2147483648~2147483647
  * @param  Length 要显示数字的长度（不包括符号位）
  */
void OLED_ShowSignedNum(uint8_t Line, uint8_t Column, int32_t Number, uint8_t Length)
{
    uint8_t i;
    uint32_t Number1;
    
    /* 处理符号位 */
    if (Number >= 0)
    {
        OLED_ShowChar(Line, Column, '+');  // 显示正号
        Number1 = Number;                  // 取绝对值
    }
    else
    {
        OLED_ShowChar(Line, Column, '-');  // 显示负号
        Number1 = -Number;                 // 取绝对值
    }
    
    /* 显示数字部分 */
    for (i = 0; i < Length; i++)                            
    {
        OLED_ShowChar(Line, Column + i + 1, 
                     Number1 / OLED_Pow(10, Length - i - 1) % 10 + '0');
    }
}

/**
  * @brief  OLED显示十六进制数字
  * @param  Line 起始行位置，范围：1~4
  * @param  Column 起始列位置，范围：1~16
  * @param  Number 要显示的数字，范围：0~0xFFFFFFFF
  * @param  Length 要显示数字的长度（1~8位）
  */
void OLED_ShowHexNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length)
{
    uint8_t i, SingleNumber;
    for (i = 0; i < Length; i++)                            
    {
        /* 提取十六进制每一位 */
        SingleNumber = Number / OLED_Pow(16, Length - i - 1) % 16;
        /* 转换为字符显示 */
        if (SingleNumber < 10)
        {
            OLED_ShowChar(Line, Column + i, SingleNumber + '0');  // 0-9
        }
        else
        {
            OLED_ShowChar(Line, Column + i, SingleNumber - 10 + 'A'); // A-F
        }
    }
}

/**
  * @brief  OLED显示二进制数字
  * @param  Line 起始行位置，范围：1~4
  * @param  Column 起始列位置，范围：1~16
  * @param  Number 要显示的数字
  * @param  Length 要显示数字的长度（1~16位）
  */
void OLED_ShowBinNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length)
{
    uint8_t i;
    for (i = 0; i < Length; i++)                            
    {
        /* 提取二进制每一位并显示 */
        OLED_ShowChar(Line, Column + i, 
                     Number / OLED_Pow(2, Length - i - 1) % 2 + '0');
    }
}

/**
  * @brief  OLED初始化
  * @note   按照SSD1306芯片手册的初始化序列进行配置
  */
void OLED_Init(void)
{
    Delay_ms(100);           // 硬件上电延时，等待OLED稳定
    
    OLED_I2C_Init();         // 初始化I2C引脚
    
    Delay_ms(100);
    
    /* SSD1306初始化序列 */
    OLED_WriteCommand(0xAE); // 关闭显示（进入睡眠模式）
    Delay_ms(1);
    
    OLED_WriteCommand(0xD5); // 设置显示时钟分频比/振荡器频率
    OLED_WriteCommand(0x80); // 建议值
    Delay_ms(1);
    
    OLED_WriteCommand(0xA8); // 设置多路复用率（1~64）
    OLED_WriteCommand(0x3F); // 63（64MUX对应128x64）
    Delay_ms(1);
    
    OLED_WriteCommand(0xD3); // 设置显示偏移
    OLED_WriteCommand(0x00); // 无偏移
    Delay_ms(1);
    
    OLED_WriteCommand(0x40); // 设置显示开始行（行0）
    Delay_ms(1);
    
    OLED_WriteCommand(0xA1); // 设置段重映射：0xA1正常，0xA0左右反置
    Delay_ms(1);
    
    OLED_WriteCommand(0xC8); // 设置COM扫描方向：0xC8正常，0xC0上下反置
    Delay_ms(1);

    OLED_WriteCommand(0xDA); // 设置COM引脚硬件配置
    OLED_WriteCommand(0x12); // 时序配置
    Delay_ms(1);
    
    OLED_WriteCommand(0x81); // 设置对比度控制
    OLED_WriteCommand(0xCF); // 对比度值（0x00~0xFF）
    Delay_ms(1);

    OLED_WriteCommand(0xD9); // 设置预充电周期
    OLED_WriteCommand(0xF1); // 建议值
    Delay_ms(1);

    OLED_WriteCommand(0xDB); // 设置VCOMH取消选择级别
    OLED_WriteCommand(0x30); // 建议值
    Delay_ms(1);

    OLED_WriteCommand(0xA4); // 设置整个显示打开/关闭：0xA4正常，0xA5全亮
    Delay_ms(1);

    OLED_WriteCommand(0xA6); // 设置正常/倒转显示：0xA6正常，0xA7倒转
    Delay_ms(1);

    OLED_WriteCommand(0x8D); // 设置电荷泵
    OLED_WriteCommand(0x14); // 启用电荷泵（必须，否则不显示）
    Delay_ms(1);

    OLED_WriteCommand(0xAF); // 开启显示
    Delay_ms(100);           // 等待显示稳定
    
    OLED_Clear();            // 清屏
}
