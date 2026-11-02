/*
 * display_manager_enhanced.c
 *
 *  Gestor de pantalla ST7735 (0.96" 80x160)
 *  Encapsula toda la lógica de visualización
 *  Created on: 21/05/2026
 *      Author: joadj
 */

#include "display_manager.h"
#include "st7735_text_enhanced.h"  // Cambio: incluir versión mejorada
#include <math.h>
#include <stdio.h>
#include "main.h"

/* ╔════════════════════════════════════════════════════════════════╗
   ║  VARIABLES GLOBALES PRIVADAS                                   ║
   ╚════════════════════════════════════════════════════════════════╝ */
ST7735_Object_t display_st7735;
static ST7735_Text_Enhanced_t display_text;  // Cambio: usar versión mejorada
static uint32_t last_update_tick = 0;
static uint8_t display_initialized = 0;

extern SPI_HandleTypeDef hspi4;
extern TIM_HandleTypeDef htim1;

#define DISPLAY_UPDATE_INTERVAL_MS  500

/* ╔════════════════════════════════════════════════════════════════╗
   ║  FUNCIONES PRIVADAS                                             ║
   ╚════════════════════════════════════════════════════════════════╝ */

/* Las funciones de bus IO se mantienen igual */
static int32_t LCD_IO_Init(void)
{
	HAL_GPIO_WritePin(GPIOE, LCD_CS_Pin, GPIO_PIN_SET);
	return 0;
}

static int32_t LCD_IO_DeInit(void)
{
	return 0;
}

static int32_t LCD_IO_WriteReg(uint8_t Reg, uint8_t *pData, uint32_t Length)
{
	int32_t result = 0;
	HAL_GPIO_WritePin(GPIOE, LCD_CS_Pin, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(GPIOE, LCD_WR_RS_Pin, GPIO_PIN_RESET);
	if (HAL_SPI_Transmit(&hspi4, &Reg, 1, HAL_MAX_DELAY) != HAL_OK) {
		result = -1;
	}
	if (result == 0 && Length > 0 && pData != NULL) {
		HAL_GPIO_WritePin(GPIOE, LCD_WR_RS_Pin, GPIO_PIN_SET);
		if (HAL_SPI_Transmit(&hspi4, pData, (uint16_t)Length, HAL_MAX_DELAY) != HAL_OK) {
			result = -1;
		}
	}
	HAL_GPIO_WritePin(GPIOE, LCD_CS_Pin, GPIO_PIN_SET);
	return result;
}

static int32_t LCD_IO_SendData(uint8_t *pData, uint32_t Length)
{
	int32_t result = 0;
	if (Length == 0 || pData == NULL) return 0;
	HAL_GPIO_WritePin(GPIOE, LCD_CS_Pin, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(GPIOE, LCD_WR_RS_Pin, GPIO_PIN_SET);
	if (HAL_SPI_Transmit(&hspi4, pData, (uint16_t)Length, HAL_MAX_DELAY) != HAL_OK) {
		result = -1;
	}
	HAL_GPIO_WritePin(GPIOE, LCD_CS_Pin, GPIO_PIN_SET);
	return result;
}

static int32_t LCD_IO_GetTick(void)
{
	return (int32_t)HAL_GetTick();
}

static int32_t LCD_IO_ReadReg(uint8_t Reg, uint8_t *pData)
{
	return -1;
}

static int32_t LCD_IO_RecvData(uint8_t *pData, uint32_t Length)
{
	return -1;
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
		 return 1;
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
			 .GetTick   = LCD_IO_GetTick
	 };

	 if (ST7735_RegisterBusIO(&display_st7735, &io_bus) != ST7735_OK) {
		 printf("[DISPLAY] ERROR: RegisterBusIO falló\r\n");
		 return 0;
	 }

	 /* Inicializar contexto de texto con versión mejorada */
	 ST7735_Text_Enhanced_Init(&display_text, &display_st7735, COLOR_WHITE, COLOR_BLACK);


	 /* Configuración de pantalla */
	 ST7735_Ctx_t display_config = {
			 .Width = 80,
			 .Height = 160,
			 .Orientation = ST7735_ORIENTATION_PORTRAIT,
			 .Panel = BOE_Panel,
			 .Type = ST7735_0_9_inch_screen
	 };

	 if (ST7735_Init(&display_st7735, ST7735_FORMAT_DEFAULT, &display_config) != ST7735_OK) {
		 printf("[DISPLAY] ERROR: Inicialización de ST7735 falló\r\n");
		 return 0;
	 }

	 if (ST7735_DisplayOn(&display_st7735) != ST7735_OK) {
		 printf("[DISPLAY] ERROR: No se puede encender pantalla\r\n");
		 return 0;
	 }

	 /* Limpiar pantalla */
	 ST7735_Text_Enhanced_Clear(&display_text);

	 /* Mensaje de bienvenida con color */

	 ST7735_Text_Enhanced_SetCursor(&display_text, 15, 5);
	 ST7735_Text_Enhanced_DrawStringColor(&display_text, "SISMOGRAFO", COLOR_WHITE);

	 ST7735_Text_Enhanced_SetCursor(&display_text, 20, 20);
	 ST7735_Text_Enhanced_DrawStringColor(&display_text, "POPAYAN", COLOR_WHITE);

	 ST7735_Text_Enhanced_SetCursor(&display_text, 0, 140);
	 ST7735_Text_Enhanced_DrawStringColor(&display_text, "Iniciando...", COLOR_WHITE);

	 /* Encabezado en amarillo */
	 ST7735_Text_Enhanced_SetCursor(&display_text, 5, 30);
	 ST7735_Text_Enhanced_DrawStringColor(&display_text, "Aceleracion m/s", COLOR_RED);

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

	 if (!should_update_display()) {
		 return;
	 }

	 /* Convertir aceleración de g a m/s² */
	 float ax_ms2 = sensor_data->ax_g * 9.81f;
	 float ay_ms2 = sensor_data->ay_g * 9.81f;
	 float az_ms2 = sensor_data->az_g * 9.81f;
	 float magnitude = sqrtf(ax_ms2 * ax_ms2 + ay_ms2 * ay_ms2 + az_ms2 * az_ms2);

	 /* Limpiar área de datos */
	 for (uint8_t i = 3; i <= 9; i++) {
		 ST7735_Text_Enhanced_ClearLine(&display_text, i);
	 }

	 /* Eje X en rojo */
	 ST7735_Text_Enhanced_SetCursor(&display_text, 5, 40);
	 ST7735_Text_Enhanced_DrawStringColor(&display_text, "X:", 0xFFE0);
	 ST7735_Text_Enhanced_PrintfColor(&display_text, 0xFFE0, "%6.2f", ax_ms2);

	 /* Eje Y en verde */
	 ST7735_Text_Enhanced_SetCursor(&display_text, 5, 50);
	 ST7735_Text_Enhanced_DrawStringColor(&display_text, "Y:",0xF81F );
	 ST7735_Text_Enhanced_PrintfColor(&display_text, 0xF81F, "%6.2f", ay_ms2);

	 /* Eje Z en azul */
	 ST7735_Text_Enhanced_SetCursor(&display_text, 5, 60);
	 ST7735_Text_Enhanced_DrawStringColor(&display_text, "Z:", 0x07FF);
	 ST7735_Text_Enhanced_PrintfColor(&display_text, 0x07FF, "%6.2f", az_ms2);

	 /* Magnitud en cian con unidades */
	 ST7735_Text_Enhanced_SetCursor(&display_text, 5, 80);
	 ST7735_Text_Enhanced_DrawStringColor(&display_text, "MAG:", COLOR_CYAN);
	 ST7735_Text_Enhanced_PrintfColor(&display_text, COLOR_CYAN, "%6.2f ", magnitude);
	 /* Superíndice ² */
	 ST7735_Text_Enhanced_DrawStringWithSuperscript(&display_text, "", 0);

	 /* Tipo de sensor */
	 ST7735_Text_Enhanced_ClearLine(&display_text, 17);
	 ST7735_Text_Enhanced_SetCursor(&display_text, 3, 140);
	 if (sensor_data->sensor_type == 1) {
		 ST7735_Text_Enhanced_DrawStringColor(&display_text, "Sensor: mpu", COLOR_LIGHT_GRAY);
	 } else {
		 ST7735_Text_Enhanced_DrawStringColor(&display_text, "Sensor: lis3", COLOR_LIGHT_GRAY);
	 }
 }

 void DisplayManager_ShowMessage(const char *message)
 {
	 if (!display_initialized || message == NULL) {
		 return;
	 }

	 /* Limpiar área de mensaje */
	 for (uint8_t i = 10; i <= 16; i++) {
		 ST7735_Text_Enhanced_ClearLine(&display_text, i);
	 }

	 /* Mostrar mensaje en blanco */
	 ST7735_Text_Enhanced_SetCursor(&display_text, 0, 100);
	 ST7735_Text_Enhanced_DrawStringColor(&display_text, message, COLOR_WHITE);
 }

 void DisplayManager_Clear(void)
 {
	 if (!display_initialized) {
		 return;
	 }

	 ST7735_Text_Enhanced_Clear(&display_text);
	 last_update_tick = HAL_GetTick();
 }

 void DisplayManager_ShowCalibration(uint8_t step, uint8_t total)
 {
	 if (!display_initialized) {
		 return;
	 }

	 /* Limpiar líneas */
	 for (uint8_t i = 10; i <= 16; i++) {
		 ST7735_Text_Enhanced_ClearLine(&display_text, i);
	 }


	 /* Mostrar progreso en color naranja */
	 ST7735_Text_Enhanced_SetCursor(&display_text, 5, 100);
	 ST7735_Text_Enhanced_DrawStringColor(&display_text, "CALIBRACION", COLOR_ORANGE);

	 ST7735_Text_Enhanced_SetCursor(&display_text, 5, 110);
	 ST7735_Text_Enhanced_PrintfColor(&display_text, COLOR_ORANGE, "PASO:%d/%d", step, total);

	 ST7735_Text_Enhanced_SetCursor(&display_text, 5, 120);
	 ST7735_Text_Enhanced_DrawStringColor(&display_text, "Espera...", COLOR_ORANGE);
 }

 void DisplayManager_ShowSHMResult(float frequency, float magnitude)
 {
	 if (!display_initialized) {
		 return;
	 }

	 /* Limpiar líneas */
	 for (uint8_t i = 10; i <= 16; i++) {
		 ST7735_Text_Enhanced_ClearLine(&display_text, i);
	 }

	 /* Mostrar resultado en color púrpura */
	 ST7735_Text_Enhanced_SetCursor(&display_text, 0, 100);
	 ST7735_Text_Enhanced_DrawStringColor(&display_text, "SHM DETECT.", COLOR_PURPLE);

	 ST7735_Text_Enhanced_SetCursor(&display_text, 0, 110);
	 ST7735_Text_Enhanced_PrintfColor(&display_text, COLOR_PURPLE, "F:%5.2fHz", frequency);

	 ST7735_Text_Enhanced_SetCursor(&display_text, 0, 120);
	 ST7735_Text_Enhanced_PrintfColor(&display_text, COLOR_PURPLE, "M:%8.5f", magnitude);
 }
