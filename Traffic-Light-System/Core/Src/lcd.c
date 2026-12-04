/*
 * lcd.c
 *
 *  Created on: Dec 3, 2026
 *      Author: Windows
 */

#include "lcd.h"
#include <stddef.h>
#include <stdint.h>

#define LCD_RS          0x01
#define LCD_RW          0x02
#define LCD_EN          0x04
#define LCD_BACKLIGHT   0x08

#define LCD_CLEAR       0x01
#define LCD_HOME        0x02
#define LCD_ENTRY_MODE  0x06
#define LCD_DISPLAY_ON  0x0C
#define LCD_FUNCTION    0x28

#define LCD_TX_TIMEOUT  20
#define LCD_BYTES_PER_CHAR 4

static I2C_HandleTypeDef *lcd_i2c;
static uint16_t lcd_address;
static uint8_t lcd_backlight = LCD_BACKLIGHT;

static void LCD_Pack(uint8_t value, uint8_t rs, uint8_t *out) {
    uint8_t high = (uint8_t)((value & 0xF0) | lcd_backlight | rs);
    uint8_t low = (uint8_t)(((value << 4) & 0xF0) | lcd_backlight | rs);

    out[0] = (uint8_t)(high | LCD_EN);
    out[1] = (uint8_t)(high & ~LCD_EN);
    out[2] = (uint8_t)(low | LCD_EN);
    out[3] = (uint8_t)(low & ~LCD_EN);
}

static HAL_StatusTypeDef LCD_Transmit(uint8_t *data, uint16_t length) {
    return HAL_I2C_Master_Transmit(
        lcd_i2c,
        lcd_address,
        data,
        length,
        LCD_TX_TIMEOUT
    );
}

static HAL_StatusTypeDef LCD_Send4Bits(uint8_t data) {
    uint8_t buffer[2];
    uint8_t value = (uint8_t)((data & 0xF0) | lcd_backlight);

    buffer[0] = (uint8_t)(value | LCD_EN);
    buffer[1] = (uint8_t)(value & ~LCD_EN);

    return LCD_Transmit(buffer, 2);
}

static HAL_StatusTypeDef LCD_SendCommand(uint8_t command) {
    uint8_t buffer[LCD_BYTES_PER_CHAR];

    LCD_Pack(command, 0, buffer);

    return LCD_Transmit(buffer, LCD_BYTES_PER_CHAR);
}

HAL_StatusTypeDef LCD_Init(
    I2C_HandleTypeDef *hi2c,
    uint8_t address
) {
    if (hi2c == NULL || address > 0x7F) {
        return HAL_ERROR;
    }

    lcd_i2c = hi2c;
    lcd_address = (uint16_t)(address << 1);

    HAL_Delay(50);

    if (LCD_Send4Bits(0x30) != HAL_OK) return HAL_ERROR;
    HAL_Delay(5);

    if (LCD_Send4Bits(0x30) != HAL_OK) return HAL_ERROR;
    HAL_Delay(1);

    if (LCD_Send4Bits(0x30) != HAL_OK) return HAL_ERROR;
    HAL_Delay(1);

    if (LCD_Send4Bits(0x20) != HAL_OK) return HAL_ERROR;
    HAL_Delay(1);

    if (LCD_SendCommand(LCD_FUNCTION) != HAL_OK) return HAL_ERROR;
    if (LCD_SendCommand(LCD_DISPLAY_ON) != HAL_OK) return HAL_ERROR;
    if (LCD_SendCommand(LCD_CLEAR) != HAL_OK) return HAL_ERROR;
    HAL_Delay(2);
    if (LCD_SendCommand(LCD_ENTRY_MODE) != HAL_OK) return HAL_ERROR;

    return HAL_OK;
}

void LCD_Clear(void) {
    if (lcd_i2c == NULL) return;

    LCD_SendCommand(LCD_CLEAR);
    HAL_Delay(2);
}

void LCD_SetCursor(uint8_t row, uint8_t column) {
    if (lcd_i2c == NULL || row > 1 || column > 15) return;

    uint8_t address;

    if (row == 0) {
        address = 0x80 + column;
    } else {
        address = 0xC0 + column;
    }

    LCD_SendCommand(address);
}

void LCD_PrintString(char *str) {
    uint8_t buffer[LCD_LINE_LENGTH * LCD_BYTES_PER_CHAR];
    uint16_t length = 0;

    if (lcd_i2c == NULL || str == NULL) return;

    while (*str) {
        LCD_Pack((uint8_t)*str, LCD_RS, &buffer[length]);
        length += LCD_BYTES_PER_CHAR;
        str++;

        if (length >= sizeof(buffer)) {
            if (LCD_Transmit(buffer, length) != HAL_OK) {
                return;
            }
            length = 0;
        }
    }

    if (length > 0) {
        LCD_Transmit(buffer, length);
    }
}

void LCD_PrintNumber(int number) {
    if (lcd_i2c == NULL) return;

    char buffer[13];
    uint8_t index = 0;
    uint8_t negative = 0;
    unsigned int value;

    if (number < 0) {
        negative = 1;
        value = 0u - (unsigned int)number;
    } else {
        value = (unsigned int)number;
    }

    do {
        buffer[index++] = (char)('0' + (value % 10));
        value /= 10;
    } while (value > 0 && index < sizeof(buffer) - 2);

    if (negative) {
        buffer[index++] = '-';
    }

    char text[13];
    uint8_t length = 0;

    while (index > 0) {
        text[length++] = buffer[--index];
    }

    text[length] = '\0';

    LCD_PrintString(text);
}

void LCD_PrintLine(uint8_t row, const char *str) {
    uint8_t buffer[(LCD_LINE_LENGTH + 1) * LCD_BYTES_PER_CHAR];
    uint8_t ended = 0;

    if (lcd_i2c == NULL || str == NULL || row > 1) return;

    LCD_Pack((uint8_t)(row == 0 ? 0x80 : 0xC0), 0, buffer);

    for (uint8_t i = 0; i < LCD_LINE_LENGTH; i++) {
        char c = ' ';

        if (!ended && str[i] != '\0') {
            c = str[i];
        } else {
            ended = 1;
        }

        LCD_Pack((uint8_t)c, LCD_RS, &buffer[(i + 1) * LCD_BYTES_PER_CHAR]);
    }

    LCD_Transmit(buffer, sizeof(buffer));
}
