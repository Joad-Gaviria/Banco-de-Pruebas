/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Main program body
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2026 STMicroelectronics.
 * All rights reserved.
 *
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 *
 ******************************************************************************
 */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "usb_device.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "lis3dh_driver.h"
#include "mpu6050_driver.h"
#include "reloj_medicion.h"
#include "registro_sd.h"
#include "usbd_cdc_if.h"
#include <stdio.h>
#include <string.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef enum
{
  SENSOR_NINGUNO,
  SENSOR_MPU6050,
  SENSOR_LIS3DSH
} Sensor;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define PERIODO_MUESTREO_MS 10U
#define CAPACIDAD_MUESTRAS 512U
#define CAPACIDAD_USB 256U

typedef struct
{
  float ejes[3];
  uint32_t secuencia, tick, utc_s;
  uint16_t utc_ms;
} Muestra;

typedef struct
{
  uint8_t longitud;
  char linea[96];
} TramaUSB;
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

I2C_HandleTypeDef hi2c1;
I2C_HandleTypeDef hi2c2;
RTC_HandleTypeDef hrtc;
SD_HandleTypeDef hsd1;

/* USER CODE BEGIN PV */
extern USBD_HandleTypeDef hUsbDeviceHS;

static Sensor sensor_activo;
static volatile bool midiendo;
static volatile uint32_t ultimo_tick, producidas, extraidas;
static uint32_t secuencia;
static Muestra muestras[CAPACIDAD_MUESTRAS];

static TramaUSB tramas[CAPACIDAD_USB];
static uint8_t primera_usb, siguiente_usb;
static bool boot_pendiente = true, sd_pendiente = true;
static bool cerrando, anunciando_cierre;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MPU_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
static void MX_I2C2_Init(void);
static void MX_RTC_Init(void);
/* USER CODE BEGIN PFP */
static const char *NombreSensor(void);
static uint8_t LeerAceleracion(float ejes[3]);
static uint8_t EnviarEstado(void);
static bool ExtraerMuestra(Muestra *muestra);
static void ProcesarMuestra(const Muestra *muestra);
static void AtenderUSB(void);
static void AtenderComando(void);
static uint8_t EnviarEstadoSD(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MPU Configuration--------------------------------------------------------*/
  MPU_Config();

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_I2C1_Init();
  MX_I2C2_Init();
  MX_RTC_Init();
  MX_USB_DEVICE_Init();
  /* USER CODE BEGIN 2 */
  if (MPU6050_Init(&hi2c2))
  {
    sensor_activo = SENSOR_MPU6050;
  }
  else if (LIS3DSH_Init(&hi2c1))
  {
    sensor_activo = SENSOR_LIS3DSH;
  }

  HAL_NVIC_SetPriority(PendSV_IRQn, 15, 0);
/* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    AtenderComando();
    AtenderUSB();

    Muestra muestra;
    if (ExtraerMuestra(&muestra))
    {
      ProcesarMuestra(&muestra);
    }
    else if (cerrando)
    {
      RegistroSD_Finalizar();
      cerrando = false;
      anunciando_cierre = true;
      sd_pendiente = true;
    }

    if (midiendo && RegistroSD_Sincronizar(HAL_GetTick()))
    {
      sd_pendiente = true;
    }
    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_3, midiendo || cerrando ? GPIO_PIN_SET : GPIO_PIN_RESET);
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Supply configuration update enable
  */
  HAL_PWREx_ConfigSupply(PWR_LDO_SUPPLY);

  /** Configure the main internal regulator output voltage
  */
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE0);

  while(!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI48|RCC_OSCILLATORTYPE_HSI|RCC_OSCILLATORTYPE_LSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_DIV1;
  RCC_OscInitStruct.HSICalibrationValue = 64;
  RCC_OscInitStruct.HSI48State = RCC_HSI48_ON;
  RCC_OscInitStruct.LSIState = RCC_LSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 4;
  RCC_OscInitStruct.PLL.PLLN = 34;
  RCC_OscInitStruct.PLL.PLLP = 1;
  RCC_OscInitStruct.PLL.PLLQ = 3;
  RCC_OscInitStruct.PLL.PLLR = 2;
  RCC_OscInitStruct.PLL.PLLRGE = RCC_PLL1VCIRANGE_3;
  RCC_OscInitStruct.PLL.PLLVCOSEL = RCC_PLL1VCOWIDE;
  RCC_OscInitStruct.PLL.PLLFRACN = 3072;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2
                              |RCC_CLOCKTYPE_D3PCLK1|RCC_CLOCKTYPE_D1PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.SYSCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB3CLKDivider = RCC_APB3_DIV2;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_APB2_DIV2;
  RCC_ClkInitStruct.APB4CLKDivider = RCC_APB4_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_3) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.Timing = 0x60404E72;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Analogue filter
  */
  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c1, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Digital filter
  */
  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c1, 0) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief I2C2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C2_Init(void)
{

  /* USER CODE BEGIN I2C2_Init 0 */

  /* USER CODE END I2C2_Init 0 */

  /* USER CODE BEGIN I2C2_Init 1 */

  /* USER CODE END I2C2_Init 1 */
  hi2c2.Instance = I2C2;
  hi2c2.Init.Timing = 0x60404E72;
  hi2c2.Init.OwnAddress1 = 0;
  hi2c2.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c2.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c2.Init.OwnAddress2 = 0;
  hi2c2.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
  hi2c2.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c2.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c2) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Analogue filter
  */
  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c2, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Digital filter
  */
  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c2, 0) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C2_Init 2 */

  /* USER CODE END I2C2_Init 2 */

}

/**
  * @brief RTC Initialization Function
  * @param None
  * @retval None
  */
static void MX_RTC_Init(void)
{
  /* USER CODE BEGIN RTC_Init 0 */

  /* USER CODE END RTC_Init 0 */

  /* USER CODE BEGIN RTC_Init 1 */

  /* USER CODE END RTC_Init 1 */
  hrtc.Instance = RTC;
  hrtc.Init.HourFormat = RTC_HOURFORMAT_24;
  hrtc.Init.AsynchPrediv = 124;
  hrtc.Init.SynchPrediv = 255;
  hrtc.Init.OutPut = RTC_OUTPUT_DISABLE;
  hrtc.Init.OutPutRemap = RTC_OUTPUT_REMAP_NONE;
  hrtc.Init.OutPutPolarity = RTC_OUTPUT_POLARITY_HIGH;
  hrtc.Init.OutPutType = RTC_OUTPUT_TYPE_OPENDRAIN;
  if (HAL_RTC_Init(&hrtc) != HAL_OK)
  {
    Error_Handler();
  }

  /* USER CODE BEGIN RTC_Init 2 */

  /* USER CODE END RTC_Init 2 */
}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /* USER CODE BEGIN MX_GPIO_Init_2 */
  __HAL_RCC_GPIOE_CLK_ENABLE();
  HAL_GPIO_WritePin(GPIOE, GPIO_PIN_3, GPIO_PIN_RESET);

  GPIO_InitTypeDef gpio = {0};
  gpio.Pin = GPIO_PIN_3;
  gpio.Mode = GPIO_MODE_OUTPUT_PP;
  gpio.Pull = GPIO_NOPULL;
  gpio.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOE, &gpio);
  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
static const char *NombreSensor(void)
{
  switch (sensor_activo)
  {
    case SENSOR_MPU6050: return "MPU6050";
    case SENSOR_LIS3DSH: return "LIS3DSH";
    default: return "NINGUNO";
  }
}

static uint8_t LeerAceleracion(float ejes[3])
{
  if (sensor_activo == SENSOR_MPU6050)
  {
    MPU6050_Data muestra;
    if (MPU6050_ReadAccel(&hi2c2, &muestra) != HAL_OK)
    {
      return 0U;
    }
    ejes[0] = muestra.ax_g;
    ejes[1] = muestra.ay_g;
    ejes[2] = muestra.az_g;
    return 1U;
  }

  if (sensor_activo == SENSOR_LIS3DSH)
  {
    LIS3DSH_Data muestra;
    if (LIS3DSH_ReadAccel(&hi2c1, &muestra) != HAL_OK)
    {
      return 0U;
    }
    ejes[0] = muestra.ax_g;
    ejes[1] = muestra.ay_g;
    ejes[2] = muestra.az_g;
    return 1U;
  }

  return 0U;
}

static uint8_t EnviarEstado(void)
{
  char linea[96];
  int longitud = snprintf(linea, sizeof(linea),
                          "[BOOT] fw=BANCO_PRUEBAS sensor=%s fs=%lu ts=1 rtc=%s sd=2\r\n",
                          NombreSensor(), (unsigned long)(1000U / PERIODO_MUESTREO_MS),
                          Reloj_TieneUTC() ? "utc" : "sin_hora");
  if (longitud <= 0 || (size_t)longitud >= sizeof(linea))
  {
    return USBD_FAIL;
  }
  return CDC_Transmit_HS((uint8_t *)linea, (uint16_t)longitud);
}
void Muestreo_Programar(void)
{
  if (midiendo && (HAL_GetTick() - ultimo_tick) >= PERIODO_MUESTREO_MS)
  {
    SCB->ICSR = SCB_ICSR_PENDSVSET_Msk;
  }
}

void Muestreo_Interrupcion(void)
{
  uint32_t ahora = HAL_GetTick();
  uint32_t intervalos = (ahora - ultimo_tick) / PERIODO_MUESTREO_MS;
  if (!midiendo || intervalos == 0U)
  {
    return;
  }
  ultimo_tick += intervalos * PERIODO_MUESTREO_MS;
  secuencia += intervalos;

  uint32_t indice = producidas;
  if (indice - extraidas >= CAPACIDAD_MUESTRAS)
  {
    return;
  }

  Muestra propia = {.secuencia = secuencia, .tick = ahora};
  Reloj_LeerUTC(&hrtc, &propia.utc_s, &propia.utc_ms);
  if (LeerAceleracion(propia.ejes))
  {
    muestras[indice % CAPACIDAD_MUESTRAS] = propia;
    __DMB();
    producidas = indice + 1U;
  }
}

static bool ExtraerMuestra(Muestra *muestra)
{
  uint32_t indice = extraidas;
  if (indice == producidas)
  {
    return false;
  }
  __DMB();
  *muestra = muestras[indice % CAPACIDAD_MUESTRAS];
  __DMB();
  extraidas = indice + 1U;
  return true;
}

static void ProcesarMuestra(const Muestra *muestra)
{
  char utc[20] = "";
  if (muestra->utc_s != 0U)
  {
    snprintf(utc, sizeof(utc), "%lu.%03u", (unsigned long)muestra->utc_s, (unsigned int)muestra->utc_ms);
  }

  TramaUSB *trama = &tramas[siguiente_usb];
  int longitud = snprintf(trama->linea, sizeof(trama->linea), "RAW,%.5f,%.5f,%.5f,%lu,%lu,%s\r\n",
                          (double)muestra->ejes[0], (double)muestra->ejes[1], (double)muestra->ejes[2],
                          (unsigned long)muestra->secuencia, (unsigned long)muestra->tick, utc);
  if (longitud <= 4 || (size_t)longitud >= sizeof(trama->linea))
  {
    return;
  }

  if (RegistroSD_Agregar(trama->linea + 4, (size_t)longitud - 4U))
  {
    sd_pendiente = true;
  }

  uint8_t indice_proximo = (uint8_t)(((unsigned int)siguiente_usb + 1U) % CAPACIDAD_USB);
  if (hUsbDeviceHS.dev_state == USBD_STATE_CONFIGURED && indice_proximo != primera_usb)
  {
    trama->longitud = (uint8_t)longitud;
    siguiente_usb = indice_proximo;
  }
}

static void AtenderComando(void)
{
  char comando[32];
  if (!CDC_LeerComando(comando, sizeof(comando)))
  {
    return;
  }

  if (strcmp(comando, "CMD:ESTADO") == 0)
  {
    boot_pendiente = sd_pendiente = true;
  }
  else if (strncmp(comando, "CMD:RTC,", 8U) == 0)
  {
    if (!midiendo && !cerrando)
    {
      Reloj_AjustarUTC(&hrtc, comando + 8);
    }
    boot_pendiente = true;
  }
  else if (strcmp(comando, "CMD:INICIAR") == 0)
  {
    if (!midiendo && !cerrando && !anunciando_cierre &&
        RegistroSD_Iniciar(sensor_activo != SENSOR_NINGUNO))
    {
      producidas = extraidas = secuencia = 0;
      ultimo_tick = HAL_GetTick();
      __DMB();
      midiendo = true;
    }
    sd_pendiente = true;
  }
  else if (strcmp(comando, "CMD:FINALIZAR") == 0)
  {
    if (midiendo)
    {
      midiendo = false;
      cerrando = true;
    }
    else if (!cerrando)
    {
      sd_pendiente = true;
    }
  }
}

static void AtenderUSB(void)
{
  if (hUsbDeviceHS.dev_state != USBD_STATE_CONFIGURED)
  {
    primera_usb = siguiente_usb = 0;
    boot_pendiente = sd_pendiente = true;
    anunciando_cierre = false;
    return;
  }

  if (boot_pendiente)
  {
    boot_pendiente = EnviarEstado() != USBD_OK;
    return;
  }
  if (sd_pendiente && (!anunciando_cierre || primera_usb == siguiente_usb))
  {
    if (EnviarEstadoSD() == USBD_OK)
    {
      sd_pendiente = anunciando_cierre = false;
    }
    return;
  }

  if (primera_usb != siguiente_usb)
  {
    TramaUSB *trama = &tramas[primera_usb];
    if (CDC_Transmit_HS((uint8_t *)trama->linea, trama->longitud) == USBD_OK)
    {
      primera_usb = (uint8_t)(((unsigned int)primera_usb + 1U) % CAPACIDAD_USB);
    }
  }
}

static uint8_t EnviarEstadoSD(void)
{
  char linea[64];
  int longitud = RegistroSD_Mensaje(linea, sizeof(linea));
  if (longitud <= 0 || (size_t)longitud >= sizeof(linea))
  {
    return USBD_FAIL;
  }
  return CDC_Transmit_HS((uint8_t *)linea, (uint16_t)longitud);
}
/* USER CODE END 4 */

 /* MPU Configuration */

void MPU_Config(void)
{
  MPU_Region_InitTypeDef MPU_InitStruct = {0};

  /* Disables the MPU */
  HAL_MPU_Disable();

  /** Initializes and configures the Region and the memory to be protected
  */
  MPU_InitStruct.Enable = MPU_REGION_ENABLE;
  MPU_InitStruct.Number = MPU_REGION_NUMBER0;
  MPU_InitStruct.BaseAddress = 0x0;
  MPU_InitStruct.Size = MPU_REGION_SIZE_4GB;
  MPU_InitStruct.SubRegionDisable = 0x87;
  MPU_InitStruct.TypeExtField = MPU_TEX_LEVEL0;
  MPU_InitStruct.AccessPermission = MPU_REGION_NO_ACCESS;
  MPU_InitStruct.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
  MPU_InitStruct.IsShareable = MPU_ACCESS_SHAREABLE;
  MPU_InitStruct.IsCacheable = MPU_ACCESS_NOT_CACHEABLE;
  MPU_InitStruct.IsBufferable = MPU_ACCESS_NOT_BUFFERABLE;

  HAL_MPU_ConfigRegion(&MPU_InitStruct);
  /* Enables the MPU */
  HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT);

}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
	/* User can add his own implementation to report the HAL error return state */
	__disable_irq();
	while (1)
	{
	}
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
	/* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
