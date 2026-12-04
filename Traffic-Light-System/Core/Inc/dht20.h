/*
 * dht20.h
 *
 *  Created on: Dec 3, 2026
 *      Author: Windows
 */

#ifndef DHT20_H
#define DHT20_H

#include "stm32f1xx_hal.h"

#define DHT20_I2C_ADDRESS (0x38 << 1)

HAL_StatusTypeDef DHT20_Init(I2C_HandleTypeDef *hi2c);

HAL_StatusTypeDef DHT20_Trigger(void);

HAL_StatusTypeDef DHT20_Fetch(
    float *temperature,
    float *humidity
);

#endif
