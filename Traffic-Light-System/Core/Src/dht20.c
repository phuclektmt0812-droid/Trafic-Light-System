/*
 * dht20.c
 *
 *  Created on: Dec 3, 2026
 *      Author: Windows
 */

#include "dht20.h"
#include <stddef.h>

static I2C_HandleTypeDef *dht20_i2c;

static uint8_t DHT20_CalculateCRC(uint8_t *data, uint8_t length) {
    uint8_t crc = 0xFF;

    for (uint8_t i = 0; i < length; i++) {
        crc ^= data[i];

        for (uint8_t bit = 0; bit < 8; bit++) {
            if (crc & 0x80) {
                crc = (crc << 1) ^ 0x31;
            } else {
                crc <<= 1;
            }
        }
    }

    return crc;
}

HAL_StatusTypeDef DHT20_Init(I2C_HandleTypeDef *hi2c) {
    if (hi2c == NULL) {
        return HAL_ERROR;
    }

    dht20_i2c = hi2c;

    HAL_Delay(100);

    uint8_t status;

    if (HAL_I2C_Master_Receive(
            dht20_i2c,
            DHT20_I2C_ADDRESS,
            &status,
            1,
            100
        ) != HAL_OK) {
        return HAL_ERROR;
    }

    if ((status & 0x08) == 0) {
        uint8_t command[3] = {0xBE, 0x08, 0x00};

        if (HAL_I2C_Master_Transmit(
                dht20_i2c,
                DHT20_I2C_ADDRESS,
                command,
                3,
                100
            ) != HAL_OK) {
            return HAL_ERROR;
        }

        HAL_Delay(10);
    }

    return HAL_OK;
}

HAL_StatusTypeDef DHT20_Trigger(void) {
    if (dht20_i2c == NULL) {
        return HAL_ERROR;
    }

    uint8_t command[3] = {0xAC, 0x33, 0x00};

    return HAL_I2C_Master_Transmit(
        dht20_i2c,
        DHT20_I2C_ADDRESS,
        command,
        3,
        20
    );
}

HAL_StatusTypeDef DHT20_Fetch(
    float *temperature,
    float *humidity
) {
    if (dht20_i2c == NULL ||
        temperature == NULL ||
        humidity == NULL) {
        return HAL_ERROR;
    }

    uint8_t data[7];

    if (HAL_I2C_Master_Receive(
            dht20_i2c,
            DHT20_I2C_ADDRESS,
            data,
            7,
            20
        ) != HAL_OK) {
        return HAL_ERROR;
    }

    if (data[0] & 0x80) {
        return HAL_BUSY;
    }

    if (DHT20_CalculateCRC(data, 6) != data[6]) {
        return HAL_ERROR;
    }

    uint32_t raw_humidity =
        ((uint32_t)data[1] << 12) |
        ((uint32_t)data[2] << 4) |
        ((uint32_t)data[3] >> 4);

    uint32_t raw_temperature =
        (((uint32_t)data[3] & 0x0F) << 16) |
        ((uint32_t)data[4] << 8) |
        data[5];

    *humidity = ((float)raw_humidity * 100.0f) / 1048576.0f;

    *temperature =
        ((float)raw_temperature * 200.0f) / 1048576.0f - 50.0f;

    return HAL_OK;
}
