/*
 * display_manager.c
 *
 *  Gestor de pantalla ST7735 (0.96" 80x160)
 *  Encapsula toda la lógica de visualización
 *  Created on: 21/05/2026
 *      Author: joadj
 */

#include "display_manager.h"
#include "st7735_text.h"
#include <math.h>
#include <stdio.h>
#include "main.h"

/* ╔════════════════════════════════════════════════════════════════╗
   ║  VARIABLES GLOBALES PRIVADAS                                   ║
   ╚════════════════════════════════════════════════════════════════╝ */
static ST7735_Object_t display_st7735;
static ST7735_Text_t display_text;
static uint32_t last_update_tick = 0;
static uint8_t display_initialized = 0;

extern SPI_HandleTypeDef hspi4;
extern TIM_HandleTypeDef htim1;

#define DISPLAY_UPDATE_INTERVAL_MS  500

/* ╔════════════════════════════════════════════════════════════════╗
   ║  FUNCIONES PRIVADAS                                             ║
   ╚════════════════════════════════════════════════════════════════╝ */


/* Implementación corregida de las funciones del bus IO */
static int32_t LCD_IO_Init(void)
{
    HAL_GPIO_WritePin(GPIOE, LCD_CS_Pin, GPIO_PIN_SET);
    return 0;
}

static int32_t LCD_IO_DeInit(void)
{
    return 0;
}

/* CORREGIDO: Reg cambia a uint8_t y Length a uint32_t */
static int32_t LCD_IO_WriteReg(uint8_t Reg, uint8_t *pData, uint32_t Length)
{
    int32_t result = 0;

    // 1. Activar CS (Low)
    HAL_GPIO_WritePin(GPIOE, LCD_CS_Pin, GPIO_PIN_RESET);

    // 2. Modo Comando: RS/DC pin en LOW
    HAL_GPIO_WritePin(GPIOE, LCD_WR_RS_Pin, GPIO_PIN_RESET);

    // 3. Enviar el registro/comando
    if (HAL_SPI_Transmit(&hspi4, &Reg, 1, HAL_MAX_DELAY) != HAL_OK) {
        result = -1;
    }

    // 4. Si hay parámetros, pasamos a Modo Datos
    if (result == 0 && Length > 0 && pData != NULL) {
        // Modo Datos: RS/DC pin en HIGH
        HAL_GPIO_WritePin(GPIOE, LCD_WR_RS_Pin, GPIO_PIN_SET);

        // HAL_SPI_Transmit requiere uint16_t para el tamaño, casteamos de forma segura
        if (HAL_SPI_Transmit(&hspi4, pData, (uint16_t)Length, HAL_MAX_DELAY) != HAL_OK) {
            result = -1;
        }
    }

    // 5. Desactivar CS (High)
    HAL_GPIO_WritePin(GPIOE, LCD_CS_Pin, GPIO_PIN_SET);
    return result;
}

/* CORREGIDO: Length cambia a uint32_t */
static int32_t LCD_IO_SendData(uint8_t *pData, uint32_t Length)
{
    int32_t result = 0;

    if (Length == 0 || pData == NULL) return 0;

    // 1. Activar CS (Low)
    HAL_GPIO_WritePin(GPIOE, LCD_CS_Pin, GPIO_PIN_RESET);

    // 2. Modo Datos: RS/DC pin en HIGH
    HAL_GPIO_WritePin(GPIOE, LCD_WR_RS_Pin, GPIO_PIN_SET);

    // 3. Transmitir el bloque de datos casteando el tamaño a uint16_t para la HAL
    if (HAL_SPI_Transmit(&hspi4, pData, (uint16_t)Length, HAL_MAX_DELAY) != HAL_OK) {
        result = -1;
    }

    // 4. Desactivar CS (High)
    HAL_GPIO_WritePin(GPIOE, LCD_CS_Pin, GPIO_PIN_SET);
    return result;
}


static int32_t LCD_IO_GetTick(void)
{
    return (int32_t)HAL_GetTick();
}

/* CORREGIDO: Ajuste de firmas para las funciones de lectura ficticias */
static int32_t LCD_IO_ReadReg(uint8_t Reg, uint8_t *pData)
{
    return -1;
}
static int32_t LCD_IO_RecvData(uint8_t *pData, uint32_t Length) { return -1; }


/**
 * @brief Dibuja una línea horizontal como separador
 */
static void draw_separator_line(uint8_t line_num)
{
	uint16_t y = line_num * 10;
	ST7735_DrawHLine(&display_st7735, 0, y, 80, COLOR_WHITE);
}

/**
 * @brief Verifica si es tiempo de actualizar la pantalla
 */
static uint8_t should_update_display(void)
{
	uint32_t now = HAL_GetTick();
	if ((now - last_update_tick) >= DISPLAY_UPDATE_INTERVAL_MS) {
		last_update_tick = now;
		return 1;
	}
	return 0;
}

/* ╔════════════════════════════════════════════════════════════════╗
   ║  FUNCIONES PÚBLICAS                                             ║
   ╚════════════════════════════════════════════════════════════════╝ */

uint8_t DisplayManager_Init(void)
{
	if (display_initialized) {
		return 1;  /* Ya inicializado */
	}

	printf("[DISPLAY] Inicializando pantalla ST7735...\r\n");

	HAL_TIMEx_PWMN_Start(&htim1, TIM_CHANNEL_2);

	ST7735_IO_t io_bus = {
			.Init      = LCD_IO_Init,
			.DeInit    = LCD_IO_DeInit,
			.WriteReg  = LCD_IO_WriteReg,
			.ReadReg   = LCD_IO_ReadReg,
			.SendData  = LCD_IO_SendData,
			.RecvData  = LCD_IO_RecvData,
			.GetTick   = LCD_IO_GetTick  // Usamos el Tick nativo de la HAL de STM32
	};
	if (ST7735_RegisterBusIO(&display_st7735, &io_bus) != ST7735_OK) {
		printf("[DISPLAY] ERROR: RegisterBusIO falló\r\n");
		return 0;
	}

	/* Inicializar contexto de texto */
	ST7735_Text_Init(&display_text, &display_st7735, COLOR_WHITE, COLOR_BLACK);

	/* Configuración de pantalla para 0.96" WeAct (80x160) */
	ST7735_Ctx_t display_config = {
			.Width = 80,
			.Height = 160,
			.Orientation =  ST7735_ORIENTATION_PORTRAIT,
			.Panel = BOE_Panel,
			.Type = ST7735_0_9_inch_screen
	};

	/* Inicializar driver ST7735 */
	if (ST7735_Init(&display_st7735, ST7735_FORMAT_DEFAULT, &display_config) != ST7735_OK) {
		printf("[DISPLAY] ERROR: Inicialización de ST7735 falló\r\n");
		return 0;
	}

	/* Encender pantalla */
	if (ST7735_DisplayOn(&display_st7735) != ST7735_OK) {
		printf("[DISPLAY] ERROR: No se puede encender pantalla\r\n");
		return 0;
	}


	/* Limpiar pantalla */
	ST7735_Text_Clear(&display_text);

	/* Mostrar mensaje de bienvenida */
	ST7735_Text_SetCursor(&display_text, 5, 5);
	ST7735_Text_DrawString(&display_text, "SISMOGRAFO");

	ST7735_Text_SetCursor(&display_text, 10, 15);
	ST7735_Text_DrawString(&display_text, "POPAYAN");

	ST7735_Text_SetCursor(&display_text, 0, 140);
	ST7735_Text_DrawString(&display_text, "Iniciando...");

	display_initialized = 1;
	last_update_tick = HAL_GetTick();

	printf("[DISPLAY] Pantalla ST7735 OK\r\n");
	return 1;
}

void DisplayManager_UpdateSensorData(DisplaySensorData_t *sensor_data)
{
	if (!display_initialized || sensor_data == NULL) {
		return;
	}

	/* Solo actualizar cada 500 ms para no saturar */
	if (!should_update_display()) {
		return;
	}

	/* Convertir aceleración de g a m/s² */
	float ax_ms2 = sensor_data->ax_g * 9.81f;
	float ay_ms2 = sensor_data->ay_g * 9.81f;
	float az_ms2 = sensor_data->az_g * 9.81f;

	/* Calcular magnitud */
	float magnitude = sqrtf(ax_ms2 * ax_ms2 + ay_ms2 * ay_ms2 + az_ms2 * az_ms2);

	/* Limpiar área de datos (líneas 3-9) */
	for (uint8_t i = 3; i <= 9; i++) {
		ST7735_Text_ClearLine(&display_text, i);
	}

	/* ════════════════════════════════════════════════════════════════
       LÍNEA 3: Encabezado de aceleración
       ════════════════════════════════════════════════════════════════ */
	ST7735_Text_SetCursor(&display_text, 0, 30);
	ST7735_Text_DrawString(&display_text, "ACCEL [M/S2]");

	/* ════════════════════════════════════════════════════════════════
       LÍNEAS 4-6: Valores X, Y, Z
       ════════════════════════════════════════════════════════════════ */
	ST7735_Text_SetCursor(&display_text, 0, 40);
	ST7735_Text_Printf(&display_text, "X:%6.2f", ax_ms2);

	ST7735_Text_SetCursor(&display_text, 0, 50);
	ST7735_Text_Printf(&display_text, "Y:%6.2f", ay_ms2);

	ST7735_Text_SetCursor(&display_text, 0, 60);
	ST7735_Text_Printf(&display_text, "Z:%6.2f", az_ms2);

	/* ════════════════════════════════════════════════════════════════
       LÍNEA 8: Magnitud
       ════════════════════════════════════════════════════════════════ */
	ST7735_Text_SetCursor(&display_text, 0, 80);
	ST7735_Text_Printf(&display_text, "MAG:%6.2f", magnitude);

	/* ════════════════════════════════════════════════════════════════
       LÍNEA 17: Sensor activo
       ════════════════════════════════════════════════════════════════ */
	ST7735_Text_ClearLine(&display_text, 17);
	ST7735_Text_SetCursor(&display_text, 0, 140);
	if (sensor_data->sensor_type == 1) {
		ST7735_Text_DrawString(&display_text, "SENSOR:MPU");
	} else {
		ST7735_Text_DrawString(&display_text, "SENSOR:LIS3HD");
	}
}

void DisplayManager_ShowMessage(const char *message)
{
	if (!display_initialized || message == NULL) {
		return;
	}

	/* Limpiar área de mensaje (líneas 10-16) */
	for (uint8_t i = 10; i <= 16; i++) {
		ST7735_Text_ClearLine(&display_text, i);
	}

	/* Mostrar mensaje centrado */
	ST7735_Text_SetCursor(&display_text, 0, 100);
	ST7735_Text_DrawString(&display_text, message);
}

void DisplayManager_Clear(void)
{
	if (!display_initialized) {
		return;
	}

	ST7735_Text_Clear(&display_text);
	last_update_tick = HAL_GetTick();
}

void DisplayManager_ShowCalibration(uint8_t step, uint8_t total)
{
	if (!display_initialized) {
		return;
	}

	/* Limpiar líneas de información */
	for (uint8_t i = 10; i <= 16; i++) {
		ST7735_Text_ClearLine(&display_text, i);
	}

	/* Mostrar progreso de calibración */
	ST7735_Text_SetCursor(&display_text, 0, 100);
	ST7735_Text_DrawString(&display_text, "CALIBRACION.");

	ST7735_Text_SetCursor(&display_text, 0, 110);
	ST7735_Text_Printf(&display_text, "STEP:%d/%d", step, total);

	ST7735_Text_SetCursor(&display_text, 0, 120);
	ST7735_Text_DrawString(&display_text, "ESPERA...");
}

void DisplayManager_ShowSHMResult(float frequency, float magnitude)
{
	if (!display_initialized) {
		return;
	}

	/* Limpiar líneas de resultado */
	for (uint8_t i = 10; i <= 16; i++) {
		ST7735_Text_ClearLine(&display_text, i);
	}

	/* Mostrar resultado del SHM */
	ST7735_Text_SetCursor(&display_text, 0, 100);
	ST7735_Text_DrawString(&display_text, "SHM DETECT.");

	ST7735_Text_SetCursor(&display_text, 0, 110);
	ST7735_Text_Printf(&display_text, "F:%5.2fHz", frequency);

	ST7735_Text_SetCursor(&display_text, 0, 120);
	ST7735_Text_Printf(&display_text, "M:%8.5f", magnitude);
}
