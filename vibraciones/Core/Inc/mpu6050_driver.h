/*
 * mpu6050_driver.h
 *
 *  Created on: 21/05/2026
 *      Author: joadj
 */

#ifndef INC_MPU6050_DRIVER_H_
#define INC_MPU6050_DRIVER_H_


#include "stm32h7xx_hal.h"

// Dirección I2C del MPU6050 (AD0=0 → 0x68)
#define MPU6050_I2C_ADDR    (0x68 << 1)

// Registros del MPU6050
#define MPU6050_WHO_AM_I    0x75  // Devuelve 0x68
#define MPU6050_PWR_MGMT_1  0x6B  // Gestión de potencia
#define MPU6050_ACCEL_CONFIG 0x1C // Configuración de escala
#define MPU6050_CONFIG      0x1A  // Configuración general (low-pass filter)
#define MPU6050_SMPLRT_DIV  0x19  // Divisor de frecuencia de muestreo
#define MPU6050_ACCEL_XOUT_H 0x3B // Registro base de acelerómetro

typedef struct {
    int16_t x, y, z;
    float ax_g, ay_g, az_g;
} MPU6050_Data;

/**
 * @brief Inicializa el MPU6050
 * @param hi2c Manejador I2C (I2C2)
 * @return 1 si es exitoso, 0 si hay error
 */
uint8_t MPU6050_Init(I2C_HandleTypeDef *hi2c);

/**
 * @brief Lee los datos de acelerómetro del MPU6050
 * @param hi2c Manejador I2C (I2C2)
 * @param data Estructura para almacenar los datos
 */
HAL_StatusTypeDef MPU6050_ReadAccel(I2C_HandleTypeDef *hi2c, MPU6050_Data *data);


#endif /* INC_MPU6050_DRIVER_H_ */
