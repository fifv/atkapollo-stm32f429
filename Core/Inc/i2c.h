/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file    i2c.h
 * @brief   This file contains all the function prototypes for
 *          the i2c.c file
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2025 STMicroelectronics.
 * All rights reserved.
 *
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 *
 ******************************************************************************
 */
/* USER CODE END Header */
/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __I2C_H__
#define __I2C_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

extern I2C_HandleTypeDef hi2c2;

extern I2C_HandleTypeDef hi2c3;

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

void MX_I2C2_Init(void);
void MX_I2C3_Init(void);

/* USER CODE BEGIN Prototypes */

// PCF8574各个IO的功能
enum PCF8574_IO {
    BEEP_IO = 0,      // 蜂鸣器控制引脚  	P0
    AP_INT_IO = 1,    // AP3216C中断引脚	P1
    DCMI_PWDN_IO = 2, // DCMI的电源控制引脚	P2
    USB_PWR_IO = 3,   // USB电源控制引脚	P3
    EX_IO = 4,        // 扩展IO,自定义使用 	P4
    MPU_INT_IO = 5,   // MPU9250中断引脚	P5
    RS485_RE_IO = 6,  // RS485_RE引脚		P6
    ETH_RESET_IO = 7, // 以太网复位引脚		P7
};
void PCF8574_WriteBit(uint8_t bit_index, uint8_t bit_value);

/* USER CODE END Prototypes */

#ifdef __cplusplus
}
#endif

#endif /* __I2C_H__ */

