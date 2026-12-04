/*
 * lcd.h
 *
 *  Created on: Dec 3, 2026
 *      Author: Windows
 */

#ifndef LCD_H
#define LCD_H

#include "stm32f1xx_hal.h"

#define LCD_LINE_LENGTH 16

HAL_StatusTypeDef LCD_Init(I2C_HandleTypeDef *hi2c, uint8_t address);

void LCD_Clear(void);
void LCD_SetCursor(uint8_t row, uint8_t column);
void LCD_PrintString(char *str);
void LCD_PrintNumber(int number);
void LCD_PrintLine(uint8_t row, const char *str);

#endif
