/*
 * mpu6050_driver.c
 *
 *  Created on: 21/05/2026
 *      Author: joadj
 */


#include "mpu6050_driver.h"

/**
 * @brief Lee un registro del MPU6050
 * @param hi2c Manejador I2C
 * @param reg Dirección del registro
 * @return Valor del registro
 */
static uint8_t MPU6050_ReadReg(I2C_HandleTypeDef *hi2c, uint8_t reg)
{
    uint8_t val = 0;
    HAL_I2C_Mem_Read(hi2c, MPU6050_I2C_ADDR, reg, 1, &val, 1, 10);
    return val;
}

/**
 * @brief Escribe en un registro del MPU6050
 * @param hi2c Manejador I2C
 * @param reg Dirección del registro
 * @param val Valor a escribir
 */
static void MPU6050_WriteReg(I2C_HandleTypeDef *hi2c, uint8_t reg, uint8_t val)
{
    HAL_I2C_Mem_Write(hi2c, MPU6050_I2C_ADDR, reg, 1, &val, 1, 10);
    HAL_Delay(1);  // Pequeño delay para permitir la escritura
}

/**
 * @brief Inicializa el MPU6050
 * @param hi2c Manejador I2C (I2C2)
 * @return 1 si es exitoso, 0 si hay error
 */
uint8_t MPU6050_Init(I2C_HandleTypeDef *hi2c)
{
    // Verificar WHO_AM_I
    uint8_t who = MPU6050_ReadReg(hi2c, MPU6050_WHO_AM_I);
    if (who != 0x68)
    {
        return 0;  // Dispositivo no encontrado
    }

    // Wake up: salir del modo sleep
    // PWR_MGMT_1: SLEEP=0, CYCLE=0, TEMP_DIS=0, CLKSEL=1 (oscilatador interno)
    MPU6050_WriteReg(hi2c, MPU6050_PWR_MGMT_1, 0x01);
    HAL_Delay(100);  // Esperar a que el sensor se estabilice

    // Configurar escala de acelerómetro: ±2g (sensibilidad: 16384 LSB/g)
    // ACCEL_CONFIG: AFS_SEL = 0 (±2g)
    MPU6050_WriteReg(hi2c, MPU6050_ACCEL_CONFIG, 0x00);

    // Configurar filtro paso-bajo digital (DLPF)
    // CONFIG: DLPF_CFG = 1 (184 Hz bandwidth)
    MPU6050_WriteReg(hi2c, MPU6050_CONFIG, 0x01);

    // Configurar divisor de muestreo para 100 Hz
    // SMPLRT_DIV: 100 Hz = 10 kHz / (1 + 99) = 100 Hz
    // Fórmula: fs = 100 kHz / (1 + SMPLRT_DIV)
    // Para fs = 100 Hz: SMPLRT_DIV = 99
    MPU6050_WriteReg(hi2c, MPU6050_SMPLRT_DIV, 99);

    return 1;  // Inicialización exitosa
}

/**
 * @brief Lee los datos de acelerómetro del MPU6050
 * @param hi2c Manejador I2C (I2C2)
 * @param data Estructura para almacenar los datos
 */
void MPU6050_ReadAccel(I2C_HandleTypeDef *hi2c, MPU6050_Data *data)
{
    uint8_t raw[6];

    // Leer 6 bytes comenzando en ACCEL_XOUT_H
    // El MPU6050 auto-incrementa la dirección en lecturas múltiples
    HAL_I2C_Mem_Read(hi2c, MPU6050_I2C_ADDR,
                     MPU6050_ACCEL_XOUT_H, 1, raw, 6, 10);

    // Convertir bytes a valores de 16 bits (big-endian)
    data->x = (int16_t)((raw[0] << 8) | raw[1]);
    data->y = (int16_t)((raw[2] << 8) | raw[3]);
    data->z = (int16_t)((raw[4] << 8) | raw[5]);

    // Convertir a g (gravedad)
    // Con escala ±2g: sensibilidad = 16384 LSB/g
    data->ax_g = data->x / 16384.0f;
    data->ay_g = data->y / 16384.0f;
    data->az_g = data->z / 16384.0f;
}

