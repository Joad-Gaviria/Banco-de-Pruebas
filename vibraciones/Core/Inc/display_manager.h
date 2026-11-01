/*
 * display_manager.h
 *
 *  Gestor de pantalla ST7735 (0.96" 80x160)
 *  Encapsula toda la lógica de visualización
 *  Created on: 21/05/2026
 *      Author: joadj
 */

#ifndef INC_DISPLAY_MANAGER_H_
#define INC_DISPLAY_MANAGER_H_

#include "st7735.h"
#include <stdint.h>
#include "stm32h7xx_hal.h"

/* ╔════════════════════════════════════════════════════════════════╗
   ║  ESTRUCTURA PARA DATOS DE SENSOR                               ║
   ╚════════════════════════════════════════════════════════════════╝ */
typedef struct {
    float ax_g;      /* Aceleración X en g */
    float ay_g;      /* Aceleración Y en g */
    float az_g;      /* Aceleración Z en g */
    uint8_t sensor_type;  /* 0=LIS3DSH, 1=MPU6050 */
} DisplaySensorData_t;

/* ╔════════════════════════════════════════════════════════════════╗
   ║  FUNCIONES PÚBLICAS                                             ║
   ╚════════════════════════════════════════════════════════════════╝ */

/**
 * @brief Inicializa el gestor de pantalla y configura el ST7735
 * @return 1 si es exitoso, 0 si falla
 */
uint8_t DisplayManager_Init(void);

/**
 * @brief Actualiza la pantalla con los datos del sensor
 * @param sensor_data Puntero a estructura con datos de aceleración
 */
void DisplayManager_UpdateSensorData(DisplaySensorData_t *sensor_data);

/**
 * @brief Muestra un mensaje de estado en la pantalla
 * @param message Mensaje a mostrar
 */
void DisplayManager_ShowMessage(const char *message);

/**
 * @brief Limpia la pantalla completamente
 */
void DisplayManager_Clear(void);

/**
 * @brief Muestra información de calibración
 * @param step Paso actual (1-5)
 * @param total Pasos totales
 */
void DisplayManager_ShowCalibration(uint8_t step, uint8_t total);

/**
 * @brief Muestra información de estado del SHM
 * @param frequency Frecuencia detectada (Hz)
 * @param magnitude Magnitud del pico
 */
void DisplayManager_ShowSHMResult(float frequency, float magnitude);

#endif /* INC_DISPLAY_MANAGER_H_ */
