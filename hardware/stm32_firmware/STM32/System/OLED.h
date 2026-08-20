#ifndef __OLED_H
#define __OLED_H

/**
  * @brief  OLED初始化函数
  * @note   初始化OLED硬件接口，配置GPIO，发送初始化序列
  *         清屏并设置显示参数（对比度、扫描方向等）
  */
void OLED_Init(void);

/**
  * @brief  清屏函数
  * @note   清除OLED显示缓冲区所有数据，实现全屏清空
  *         相当于将整个屏幕填充为黑色（不显示）
  */
void OLED_Clear(void);

/**
  * @brief  显示单个字符
  * @note   在指定位置显示一个ASCII字符
  *         字符大小由字库决定，通常为6x8或8x16点阵
  * @param  Line: 显示行位置，范围通常为0-7或0-3（取决于屏幕分区）
  * @param  Column: 显示列位置，范围0-127（128列像素）
  * @param  Char: 要显示的ASCII字符，如'A', '1', '@'等
  */
void OLED_ShowChar(uint8_t Line, uint8_t Column, char Char);

/**
  * @brief  显示字符串
  * @note   从指定位置开始显示一个字符串（以'\0'结尾）
  *         自动换行处理：当字符串超出屏幕宽度时会自动换到下一行
  *         支持显示中文字符（需要相应字库支持）
  * @param  Line: 起始行位置
  * @param  Column: 起始列位置
  * @param  String: 要显示的字符串指针，如"Hello World"
  */
void OLED_ShowString(uint8_t Line, uint8_t Column, char *String);

/**
  * @brief  显示无符号十进制数字
  * @note   显示指定长度的无符号十进制整数
  *         数字右对齐，不足长度时前面补空格
  *         常用于显示温度、湿度、计数等数值
  * @param  Line: 显示行位置
  * @param  Column: 显示列位置
  * @param  Number: 要显示的数字（无符号32位整数，范围0-4294967295）
  * @param  Length: 显示的数字长度（1-10）
  * @example:
  *     OLED_ShowNum(1, 0, 123, 5); // 显示"  123"（前面两个空格）
  */
void OLED_ShowNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length);

/**
  * @brief  显示有符号十进制数字
  * @note   显示指定长度的有符号十进制整数
  *         自动处理负号显示，数字右对齐
  *         常用于显示温度（可正可负）、坐标等数值
  * @param  Line: 显示行位置
  * @param  Column: 显示列位置
  * @param  Number: 要显示的数字（有符号32位整数，范围-2147483648~2147483647）
  * @param  Length: 显示的数字长度（包括符号位，1-11）
  * @example:
  *     OLED_ShowSignedNum(2, 0, -25, 4); // 显示" -25"
  */
void OLED_ShowSignedNum(uint8_t Line, uint8_t Column, int32_t Number, uint8_t Length);

/**
  * @brief  显示十六进制数字
  * @note   显示指定长度的十六进制整数
  *         数字以十六进制格式显示（0-9, A-F）
  *         常用于显示内存地址、寄存器值、颜色值等
  * @param  Line: 显示行位置
  * @param  Column: 显示列位置
  * @param  Number: 要显示的数字（无符号32位整数）
  * @param  Length: 显示的十六进制数字长度（1-8）
  * @example:
  *     OLED_ShowHexNum(3, 0, 0xABCD, 4); // 显示"ABCD"
  */
void OLED_ShowHexNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length);

/**
  * @brief  显示二进制数字
  * @note   显示指定长度的二进制整数
  *         数字以二进制格式显示（0和1）
  *         常用于显示位状态、标志位、二进制数据等
  * @param  Line: 显示行位置
  * @param  Column: 显示列位置
  * @param  Number: 要显示的数字（无符号32位整数）
  * @param  Length: 显示的二进制数字长度（1-32）
  * @example:
  *     OLED_ShowBinNum(4, 0, 0b1010, 4); // 显示"1010"
  */
void OLED_ShowBinNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length);

#endif
