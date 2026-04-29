//==================================================================
// LCD HEADER FILE FOR PIC16F877A
// 4-bit mode | Pins: RS(RA2), EN(RA3), D4(RA4), D5(RA5), D6(RE0), D7(RE1)
//==================================================================

#ifndef LCD_H
#define LCD_H

#include <xc.h>

// LCD Pin Definitions
#define LCD_RS      RA2
#define LCD_EN      RA3
#define LCD_D4      RA4
#define LCD_D5      RA5
#define LCD_D6      RE0
#define LCD_D7      RE1

// Function Prototypes
void LCD_Init(void);
void LCD_Cmd(unsigned char cmd);
void LCD_Data(unsigned char data);
void LCD_String(const char *str);
void LCD_Clear(void);
void LCD_SetCursor(unsigned char row, unsigned char col);
void LCD_Delay_ms(unsigned int ms);

#endif