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
#include "shm.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "display_manager.h"
#include "st7735_text_enhanced.h"
#include <math.h>
#include "usbd_cdc_if.h"
#include "usbd_core.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

I2C_HandleTypeDef hi2c1;
I2C_HandleTypeDef hi2c2;

SPI_HandleTypeDef hspi4;

TIM_HandleTypeDef htim1;

UART_HandleTypeDef huart1;

/* USER CODE BEGIN PV */

// Variable para indicar qué sensor está activo: 1=MPU6050, 0=LIS3DSH
static uint8_t sensor_activo = 0;  /* 1 = MPU6050, 0 = LIS3DSH */

// Sensor realmente detectado al arrancar, solo para el banner [BOOT].
// Distingue "LIS3DSH como respaldo" de "ningún sensor encontrado", cosa que
// sensor_activo no puede hacer porque en ambos casos vale 0.
// 0 = ninguno, 1 = MPU6050, 2 = LIS3DSH
static uint8_t sensor_id = 0;

extern USBD_HandleTypeDef hUsbDeviceHS;

// Muestras de warm-up antes de arrancar calibración
// Con HP_ALPHA=0.995 y fs=100Hz, constante de tiempo ≈ 500 muestras
#define WARMUP_MUESTRAS   1000U
static uint32_t warmup_cnt = 0;
static uint8_t  warmup_ok  = 0;

LIS3DSH_Data sismo_data;
MPU6050_Data mpu_data;

// Buffer de captura para Welch
// SHM_N=512, K=4 (optimizado), solapamiento=50%
// n = 512 + (4-1) * 256 = 512 + 768 = 1280 muestras × 4 bytes = ~5 KB
// Reducido para concentrar energía de picos transitorios

#define BUFFER_LEN 1280
static float buffer_muestras[BUFFER_LEN];

// Línea base y resultado SHM

static SHM_LineaBase linea_base;

// Flag: 0 = necesita calibrar, 1 = calibrado
static uint8_t calibrado = 0;

// Contador de muestras capturadas
static uint32_t idx_muestra = 0;

// Timestamp para muestreo preciso
static uint32_t tick_ultimo = 0;

// Flag: el ciclo inmediatamente posterior a una ALERTA se descarta
// porque el buffer Welch aún contiene muestras del evento
static uint8_t post_evento = 0;

// Intervalo entre muestras en ms según ODR real del sensor
// LIS3DSH configurado a 100 Hz → 10 ms entre muestras */
#define INTERVALO_MUESTREO_MS  10

#define CALIB_MEDICIONES_MAX   5       /* cuántas mediciones se acumulan   */
#define CALIB_VOTOS_MIN        3       /* mínimo de votos para aceptar pico*/
#define CALIB_TOLERANCIA_HZ    0.4f    /* ±2 bins a 0.195 Hz/bin           */

/* ── Estado de calibración ──
 * A nivel de fichero (no static dentro del lazo) para que CMD:CALIB pueda
 * reiniciarlo sin reiniciar el microcontrolador. */
static uint32_t  mediciones_calib = 0;
static uint32_t  reinicios_calib  = 0;
static SHM_Pico  calib_picos_hist[CALIB_MEDICIONES_MAX][SHM_MAX_PICOS];
static uint32_t  calib_n_hist[CALIB_MEDICIONES_MAX];

/* ── Filtro pasa-altos (estado entre muestras) ── */
static float hp_prev_in  = -1.0f;
static float hp_prev_out = 0.0f;

/* ── Identificación de ciclos y decimación de RAW ── */
#define RAW_DECIMACION_DEFECTO  10U    /* 1 de cada 10 muestras -> 10 Hz */
static uint32_t ciclo_id       = 0;
static uint32_t raw_decimacion = RAW_DECIMACION_DEFECTO;
static uint32_t raw_contador   = 0;

/* ── Pantalla ST7735 ──
 * DisplayManager_UpdateSensorData() se refresca como mucho cada 500 ms
 * (DISPLAY_UPDATE_INTERVAL_MS), pero cada refresco bloquea el lazo ~100 ms.
 * Con muestreo a 10 ms eso bajaba la fs real a ~84 Hz y "estiraba" todas las
 * frecuencias del espectro un 18 %.
 * CMD:PANTALLA 0 la deja desactivada durante las capturas; la inicialización
 * (DisplayManager_Init) se hace igual en el arranque. */
static uint8_t pantalla_activa = 1;


/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MPU_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_I2C1_Init(void);
static void MX_I2C2_Init(void);
static void MX_SPI4_Init(void);
static void MX_TIM1_Init(void);
/* USER CODE BEGIN PFP */
/* Comandos por USB CDC (implementado en usbd_cdc_if.c) */
extern int CDC_LeerComando(char *dst, uint16_t max);

static void Calibracion_Reiniciar(void);
static void USB_ProcesarComando(const char *cmd);
static void ImprimirBoot(void);

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/*
 * Tiempo máximo (ms) que _write espera al USB antes de descartar una línea.
 * Con el CDC HS un paquete pequeño sale en ~1 microframe, así que en la
 * práctica nunca se agota; solo protege si el host deja de leer.
 */
#define CDC_TX_TIMEOUT_MS   2U

int _write(int file, char *ptr, int len)
{
	(void)file;

	if (len <= 0)
	{
		return 0;
	}

	if (hUsbDeviceHS.dev_state != USBD_STATE_CONFIGURED)
	{
		return len;
	}

	USBD_CDC_HandleTypeDef *hcdc =
			(USBD_CDC_HandleTypeDef*)hUsbDeviceHS.pClassData;
	uint32_t t0 = HAL_GetTick();

	/* 1) Encolar el paquete esperando a que el endpoint IN esté libre.
	 *    Antes se descartaba la línea si CDC_Transmit_HS devolvía USBD_BUSY. */
	while (CDC_Transmit_HS((uint8_t*)ptr, len) != USBD_OK)
	{
		if ((HAL_GetTick() - t0) >= CDC_TX_TIMEOUT_MS)
		{
			return len;   /* host mudo: se descarta para no bloquear */
		}
	}

	/* 2) Esperar a que el paquete salga de verdad.
	 *    Al volver, newlib reutiliza el mismo buffer de stdio: si el USB
	 *    todavía lo está leyendo se corrompen o duplican las líneas. */
	if (hcdc != NULL)
	{
		while (hcdc->TxState != 0)
		{
			if ((HAL_GetTick() - t0) >= CDC_TX_TIMEOUT_MS)
			{
				break;
			}
		}
	}

	return len;
}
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
  MX_USART1_UART_Init();
  MX_I2C1_Init();
  MX_I2C2_Init();
  MX_SPI4_Init();
  MX_TIM1_Init();
  MX_USB_DEVICE_Init();
  /* USER CODE BEGIN 2 */

	HAL_Delay(8000); //Tiempo para alcanzar a incializar


	printf("--- Sismografo Popayan: MPU6050/LIS3DSH ---\r\n");
	HAL_Delay(10);

	if (MPU6050_Init(&hi2c2)) {
		printf("Sensor MPU6050 OK (WHO_AM_I: 0x68) - ACTIVO\r\n");
		sensor_activo = 1;  /* MPU6050 es el principal */
		sensor_id     = 1;
	} else {
		printf("MPU6050 no encontrado, usando LIS3DSH como respaldo...\r\n");
		if (LIS3DSH_Init(&hi2c1)) {
			printf("Sensor LIS3DSH OK (WHO_AM_I: 0x3F) - ACTIVO\r\n");
			sensor_activo = 0;  /* LIS3DSH como respaldo */
			sensor_id     = 2;
		} else {
			printf("ERROR: Ningún sensor encontrado\r\n");
			sensor_activo = 0;  /* Por defecto LIS3DSH */
			sensor_id     = 0;
		}
	}
	/* Inicializar línea base como inválida */
	memset(&linea_base, 0, sizeof(linea_base));
	linea_base.valida = 0;

	/* Inicializar pantalla ST7735 */
	DisplayManager_Init();

	/* Identificación del firmware y configuración del pipeline */
	ImprimirBoot();

	printf("Iniciando calibracion (edificio en reposo)...\r\n");
	tick_ultimo = HAL_GetTick();

	/* Inicialización del filtro HP: -1.0f es el centinela de "sin inicializar"
	 * (el estado vive a nivel de fichero para poder reiniciarlo por comando) */
	// α = fc / (fc + fs) con fc=0.5Hz, fs=100Hz → α ≈ 0.995
#define HP_ALPHA 0.9950f

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
	while (1)
	{

		/* ════════════════════════════════════════════════════════════════════
		 *  PASO 0 — Comandos por USB (no bloqueantes)
		 *  CMD:CALIB  reinicia calibración y línea base
		 *  CMD:RESET  reinicia el microcontrolador
		 *  CMD:RAW n  cambia la decimación de RAW (1 de cada n muestras)
		 *  CMD:ESTADO imprime el estado actual
		 * ════════════════════════════════════════════════════════════════════ */
		{
			char cmd[64];
			if (CDC_LeerComando(cmd, (uint16_t)sizeof(cmd)))
			{
				USB_ProcesarComando(cmd);
			}
		}

		/* ════════════════════════════════════════════════════════════════════
		 *  PASO 1 — Muestreo con temporización precisa (cada 10 ms = 100 Hz)
		 * ════════════════════════════════════════════════════════════════════ */

		uint32_t tick_ahora = HAL_GetTick();

		if ((tick_ahora - tick_ultimo) >= INTERVALO_MUESTREO_MS)
		{
			/* Rejilla de muestreo exacta: se avanza de 10 en 10 ms en lugar de
			 * saltar al instante actual, para que el jitter del lazo no
			 * desplace las muestras (afecta a la resolución de la FFT).
			 * Si el retraso supera 5 intervalos (p. ej. un refresco de pantalla
			 * o un bloque de printf), se resincroniza: es preferible perder un
			 * tramo a rellenarlo con muestras tomadas en ráfaga. */
			if ((tick_ahora - tick_ultimo) > (5U * INTERVALO_MUESTREO_MS))
			{
				tick_ultimo = tick_ahora;
			}
			else
			{
				tick_ultimo += INTERVALO_MUESTREO_MS;
			}

			/* Leer acelerómetro del sensor activo */
			if (sensor_activo == 1) {
				/* Usar MPU6050 */
				MPU6050_ReadAccel(&hi2c2, &mpu_data);
				sismo_data.x = mpu_data.x;
				sismo_data.y = mpu_data.y;
				sismo_data.z = mpu_data.z;
				sismo_data.ax_g = mpu_data.ax_g;
				sismo_data.ay_g = mpu_data.ay_g;
				sismo_data.az_g = mpu_data.az_g;
			} else {
				/* Usar LIS3DSH como respaldo */
				LIS3DSH_ReadAccel(&hi2c1, &sismo_data);
			}

			/* Refresco de la pantalla (bloquea ~100 ms cada 500 ms). Con
			 * CMD:PANTALLA 0 se omite para no perder muestras. */
			if (pantalla_activa)
			{
				DisplaySensorData_t display_data = {
						.ax_g = sismo_data.ax_g,
						.ay_g = sismo_data.ay_g,
						.az_g = sismo_data.az_g,
						.sensor_type = sensor_activo
				};
				DisplayManager_UpdateSensorData(&display_data);
			}

			/* Magnitud escalar del vector 3D */
			float muestra_raw = sqrtf(
					sismo_data.ax_g * sismo_data.ax_g +
					sismo_data.ay_g * sismo_data.ay_g +
					sismo_data.az_g * sismo_data.az_g);

			/* Filtro paso-alto primer orden (elimina DC / gravedad)
			 * y = α * (y_prev + x - x_prev)
			 * con α = 0.995 → fc ≈ 0.5 Hz a fs = 100 Hz
			 * PROBLEMA 2: Inicialización inteligente para evitar transitorio.
			 * En la primera muestra (hp_prev_in < 0), copiar valores sin procesar
			 * el filtro aún, para no introducir un paso escalón 0 → 1g */
			float muestra_hp;
			if (hp_prev_in < 0.0f) {
				/* Primera muestra: inicializar sin transitorio */
				hp_prev_in  = muestra_raw;
				hp_prev_out = 0.0f;
				muestra_hp  = 0.0f;  /* No procesar aún, descartar esta muestra */
			} else {
				/* Muestras subsecuentes: filtro normal */
				muestra_hp  = HP_ALPHA * (hp_prev_out + muestra_raw - hp_prev_in);
				hp_prev_in  = muestra_raw;
				hp_prev_out = muestra_hp;
			}

			/* ── Warm-up: descarta las primeras 500 muestras ──
			 * El filtro HP necesita ~1000 muestras (10 s) para estabilizarse.
			 * Hasta que no pase ese tiempo, los valores tienen un transitorio
			 * DC que contaminaría el primer espectro de calibración.          */
			if (!warmup_ok)
			{
				warmup_cnt++;
				if (warmup_cnt >= WARMUP_MUESTRAS)   /* WARMUP_MUESTRAS = 1000 */
				{
					warmup_ok = 1;
					printf("[HP] Filtro en regimen. Iniciando captura.\r\n");
				}
				/* No guardamos muestra, no imprimimos RAW durante warm-up    */
			}
			else
			{
				/* Guardar muestra en el buffer de captura */
				buffer_muestras[idx_muestra] = muestra_hp;
				idx_muestra++;

				/* Feedback serie decimado (1 de cada raw_decimacion muestras).
				 * A 100 Hz el RAW no aporta al análisis modal y satura el CDC. */
				if (++raw_contador >= raw_decimacion)
				{
					raw_contador = 0;
					printf("RAW,%.4f,%.4f,%.4f\r\n",
							sismo_data.ax_g,
							sismo_data.ay_g,
							sismo_data.az_g);
				}
			}
		}

		/* ════════════════════════════════════════════════════════════════════
		 *  PASO 2 — Buffer lleno (1280 muestras con K=4) → procesar espectro
		 * ════════════════════════════════════════════════════════════════════ */
		if (idx_muestra >= BUFFER_LEN)
		{
			idx_muestra = 0;   /* reinicia contador para el siguiente ciclo   */

			/* ── Llamar al pipeline SHM ── */
			printf("T1: Iniciando SHM_Procesar...\r\n");
			uint32_t t_ini = HAL_GetTick();

			SHM_Resultado res_test;

			if (SHM_Procesar(buffer_muestras, BUFFER_LEN,
					calibrado ? &linea_base : NULL,
							&res_test) != 0)
			{
				printf("ERROR: SHM_Procesar fallo\r\n");
				continue;   /* volver al while(1) sin procesar nada           */
			}

			uint32_t t_fin = HAL_GetTick();
			printf("T2: SHM_Procesar termino en %lu ms\r\n",
					(unsigned long)(t_fin - t_ini));

			ciclo_id++;

			/* ── Imprimir espectro 0–20 Hz ──
			 * ESPECTRO_META y ESPECTRO_FIN son aditivos: la interfaz actual
			 * los ignora (no son pares f,m) pero permiten verificar que el
			 * bloque llegó completo (n = 102 bins para 0–20 Hz). */
			printf("ESPECTRO_META,%lu,%d,%.0f\r\n",
					(unsigned long)ciclo_id, SHM_N, SHM_FS_HZ);
			printf("ESPECTRO_START\r\n");
			uint32_t bins_enviados = 0;
			for (uint32_t k = 0; k < SHM_N / 2; k++)
			{
				float freq = (float)k * SHM_FS_HZ / (float)SHM_N;
				if (freq > 0.0f && freq < 20.0f)
				{
					printf("%.3f,%.6f\r\n",
							freq,
							shm_espectro_publico[k].magnitud);
					bins_enviados++;
				}
			}
			printf("ESPECTRO_END\r\n");
			printf("ESPECTRO_FIN,%lu,%lu\r\n",
					(unsigned long)ciclo_id,
					(unsigned long)bins_enviados);

			/* ── Imprimir picos detectados ── */
			printf("PICOS:%lu\r\n", (unsigned long)res_test.n_picos);
			for (uint32_t i = 0; i < res_test.n_picos; i++)
			{
				printf("PICO %lu: %.2f Hz mag=%.5f\r\n",
						(unsigned long)(i + 1),
						res_test.picos[i].frecuencia_hz,
						res_test.picos[i].magnitud);
			}

			/* ════════════════════════════════════════════════════════════════
			 *  PASO 3 — Flujo de calibración (primeras 5 mediciones)
			 *
			 *  Novedad respecto al código anterior:
			 *  En lugar de grabar la LB con los picos de la medición 5,
			 *  ahora acumulamos los picos de las 5 mediciones y solo
			 *  aceptamos un pico si aparece en ≥ 3 de las 5 mediciones
			 *  dentro de una tolerancia de ±0.4 Hz (≈ ±2 bins).
			 *
			 *  Esto filtra los bins de ruido blanco, que cambian de frecuencia
			 *  en cada ciclo, y solo graba los modos estructurales reales,
			 *  que permanecen estables.
			 * ════════════════════════════════════════════════════════════════ */
			if (!calibrado)
			{
				/* El historial de calibración vive a nivel de fichero
				 * (ver USER CODE BEGIN PV) para poder reiniciarlo por comando. */

				/* Si no hay picos, no cuenta como medición válida */
				if (res_test.n_picos == 0)
				{
					printf("[CALIB] Sin picos detectados, reintentando...\r\n");
					continue;
				}

				/* Guardar picos de esta medición en el historial */
				calib_n_hist[mediciones_calib] = res_test.n_picos;
				for (uint32_t i = 0; i < res_test.n_picos; i++)
				{
					calib_picos_hist[mediciones_calib][i] = res_test.picos[i];
				}
				mediciones_calib++;

				printf("[CALIB] Medicion %lu de %d acumulada.\r\n",
						(unsigned long)mediciones_calib, CALIB_MEDICIONES_MAX);

				/* Mostrar progreso de calibración en pantalla */
				if (pantalla_activa)
				{
					DisplayManager_ShowCalibration(mediciones_calib, CALIB_MEDICIONES_MAX);
				}
				/* ── ¿Ya tenemos las N mediciones necesarias? ── */
				if (mediciones_calib < CALIB_MEDICIONES_MAX)
				{
					/* Todavía faltan mediciones, seguir capturando */
					continue;
				}

				/* ── Votación de picos ──────────────────────────────────────
				 * Para cada pico de la medición 0 (referencia), contamos
				 * cuántas de las otras mediciones tienen un pico cercano
				 * (dentro de CALIB_TOLERANCIA_HZ).
				 * Si el pico aparece en CALIB_VOTOS_MIN o más mediciones,
				 * es consistente → se incluye en la LB.
				 * Los bins de ruido blanco raramente coinciden entre ciclos.  */
				SHM_Pico picos_consistentes[SHM_MAX_PICOS];
				uint32_t n_consistentes = 0;

				/* Revisar picos de TODAS las mediciones como candidatos,
				 * no solo los de la medición 0                          */
				for (uint32_t m_ref = 0; m_ref < CALIB_MEDICIONES_MAX && n_consistentes < SHM_MAX_PICOS; m_ref++)
				{
					for (uint32_t p = 0; p < calib_n_hist[m_ref] && n_consistentes < SHM_MAX_PICOS; p++)
					{
						float f_ref = calib_picos_hist[m_ref][p].frecuencia_hz;

						/* ¿Este pico ya fue aceptado antes? Evitar duplicados */
						uint8_t ya_aceptado = 0;
						for (uint32_t c = 0; c < n_consistentes; c++) {
							if (fabsf(picos_consistentes[c].frecuencia_hz - f_ref) <= CALIB_TOLERANCIA_HZ) {
								ya_aceptado = 1;
								break;
							}
						}
						if (ya_aceptado) continue;

						/* Contar votos en todas las mediciones */
						uint32_t votos = 0;
						float mag_acum = 0.0f;
						for (uint32_t m = 0; m < CALIB_MEDICIONES_MAX; m++)
						{
							for (uint32_t q = 0; q < calib_n_hist[m]; q++)
							{
								float dist = fabsf(calib_picos_hist[m][q].frecuencia_hz - f_ref);
								if (dist <= CALIB_TOLERANCIA_HZ)
								{
									votos++;
									mag_acum += calib_picos_hist[m][q].magnitud;
									break;
								}
							}
						}

						if (votos >= CALIB_VOTOS_MIN)
						{
							picos_consistentes[n_consistentes].frecuencia_hz = f_ref;
							picos_consistentes[n_consistentes].magnitud = mag_acum / (float)votos;
							picos_consistentes[n_consistentes].fase = calib_picos_hist[m_ref][p].fase;
							n_consistentes++;
							printf("[CALIB] Pico ACEPTADO: %.2f Hz (%lu/%d votos)\r\n",
									f_ref, (unsigned long)votos, CALIB_MEDICIONES_MAX);
						}
						else
						{
							printf("[CALIB] Pico RECHAZADO: %.2f Hz (solo %lu votos)\r\n",
									f_ref, (unsigned long)votos);
						}
					}
				}

				/* ── ¿Hay picos consistentes para grabar la LB? ── */
				if (n_consistentes == 0)
				{
					reinicios_calib++;
					printf("[CALIB] Sin picos consistentes. Reinicio %lu. Reiniciando...\r\n",
							(unsigned long)reinicios_calib);

					/* PROBLEMA 5: Fallback mejorado.
					 * Después de 3 reinicios fallidos, intentar votación con umbral reducido a 2.
					 * Si aún así no hay picos válidos, NO grabar una línea base basura.
					 * Mejor emitir advertencia y esperar a que se estabilice el edificio. */
					if (reinicios_calib >= 3) {
						printf("[CALIB] Bajando umbral de votos a 2 por reinicios repetidos.\r\n");
						/* Repetir votación con CALIB_VOTOS_MIN - 1 = 2 */
						SHM_Pico picos_fallback[SHM_MAX_PICOS];
						uint32_t n_fallback = 0;

						for (uint32_t m_ref = 0; m_ref < CALIB_MEDICIONES_MAX && n_fallback < SHM_MAX_PICOS; m_ref++)
						{
							for (uint32_t p = 0; p < calib_n_hist[m_ref] && n_fallback < SHM_MAX_PICOS; p++)
							{
								float f_ref = calib_picos_hist[m_ref][p].frecuencia_hz;
								uint8_t ya_aceptado = 0;
								for (uint32_t c = 0; c < n_fallback; c++) {
									if (fabsf(picos_fallback[c].frecuencia_hz - f_ref) <= CALIB_TOLERANCIA_HZ) {
										ya_aceptado = 1;
										break;
									}
								}
								if (ya_aceptado) continue;

								uint32_t votos = 0;
								float mag_acum = 0.0f;
								for (uint32_t m = 0; m < CALIB_MEDICIONES_MAX; m++)
								{
									for (uint32_t q = 0; q < calib_n_hist[m]; q++)
									{
										float dist = fabsf(calib_picos_hist[m][q].frecuencia_hz - f_ref);
										if (dist <= CALIB_TOLERANCIA_HZ)
										{
											votos++;
											mag_acum += calib_picos_hist[m][q].magnitud;
											break;
										}
									}
								}

								if (votos >= 2)  /* Umbral reducido */
								{
									picos_fallback[n_fallback].frecuencia_hz = f_ref;
									picos_fallback[n_fallback].magnitud = mag_acum / (float)votos;
									picos_fallback[n_fallback].fase = calib_picos_hist[m_ref][p].fase;
									n_fallback++;
								}
							}
						}

						if (n_fallback > 0) {
							/* Se encontraron picos con umbral reducido: grabar */
							SHM_GrabarLineaBase(&linea_base, picos_fallback, n_fallback);
							calibrado = 1;
							reinicios_calib = 0;
							printf("[CALIB] LB grabada con %lu picos (votos reducidos a 2).\r\n",
									(unsigned long)n_fallback);
							mediciones_calib = 0;
							continue;
						} else {
							/* PROBLEMA 5: Ni siquiera con umbral 2 hay picos. NO calibrar con basura. */
							printf("[CALIB] WARNING: edificio sin modos estables detectables.\r\n");
							printf("[CALIB] Revisar umbral efectivo (%.6f g, CMD:UMBRAL) y ruido.\r\n",
									(double)shm_umbral_pico);
							reinicios_calib = 0;  /* Reset counter, volver a intentar */
							mediciones_calib = 0;
							continue;
						}
					}
					mediciones_calib = 0;
					continue;
				}

				/* Grabar línea base con los picos validados */
				SHM_GrabarLineaBase(&linea_base,
						picos_consistentes,
						n_consistentes);
				calibrado = 1;

				printf("[CALIB] LB grabada con %lu picos consistentes. "
						"Sistema CALIBRADO.\r\n",
						(unsigned long)n_consistentes);

				/* El DI de este ciclo no es válido (LB recién grabada).
				 * Saltamos al siguiente ciclo para el primer DI real.          */
				continue;

			}   /* fin if (!calibrado) */

			/* ════════════════════════════════════════════════════════════════
			 *  PASO 4 — Sistema calibrado: evaluar salud estructural
			 * ════════════════════════════════════════════════════════════════ */

			/* ── Invalidar el primer ciclo posterior a una ALERTA ──────────
			 * Problema observado: cuando termina una excitación, el buffer
			 * Welch de 1280 muestras (12.8 s) todavía contiene energía del
			 * evento. Esto produce un DI de ~54 en el ciclo siguiente aunque
			 * la estructura esté en reposo (falsa alarma).
			 *
			 * Solución: si el ciclo anterior fue ALERTA y este ya no lo es,
			 * el buffer está contaminado → se descarta silenciosamente.
			 * Si el ciclo anterior fue ALERTA Y este también lo es, es un
			 * evento real que continúa → se reporta normalmente.
			 * PROBLEMA 1: Resetear explícitamente el filtro HP al fin de alerta */
			if (post_evento && res_test.estado != SHM_ESTADO_ALERTA)
			{
				printf("[POST_EVENTO] Reseteando filtro HP y descartando ciclo.\r\n");
				/* Resetear el filtro para evitar transitorio prolongado post-evento */
				hp_prev_in  = -1.0f;  /* Marcar para reinicialización en la próxima muestra */
				hp_prev_out = 0.0f;
				/* Forzar nuevo warm-up: el filtro debe estabilizarse nuevamente */
				warmup_ok   = 0;
				warmup_cnt  = 0;
				post_evento = 0;   /* consumir el flag, el siguiente es limpio */
				continue;
			}

			/* Actualizar flag para el próximo ciclo */
			post_evento = (res_test.estado == SHM_ESTADO_ALERTA) ? 1 : 0;

			/* ── Imprimir DI y estado ── */
			printf("DI:%.5f Estado:%d Ciclo:%lu\r\n",
					res_test.damage_index,
					res_test.estado,
					(unsigned long)ciclo_id);

			/* Mensaje de diagnóstico legible */
			switch (res_test.estado)
			{
			case SHM_ESTADO_SANO:
				printf(">>> SANO (DI < 2%%)\r\n");
				break;
			case SHM_ESTADO_VIGILAR:
				printf(">>> VIGILAR (2%% <= DI < 5%%)\r\n");
				break;
			case SHM_ESTADO_ALERTA:
				printf(">>> ALERTA (DI >= 5%%)\r\n");
				break;
			default:
				break;
			}

		}
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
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
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI48|RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_DIV1;
  RCC_OscInitStruct.HSICalibrationValue = 64;
  RCC_OscInitStruct.HSI48State = RCC_HSI48_ON;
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
  * @brief SPI4 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI4_Init(void)
{

  /* USER CODE BEGIN SPI4_Init 0 */

  /* USER CODE END SPI4_Init 0 */

  /* USER CODE BEGIN SPI4_Init 1 */

  /* USER CODE END SPI4_Init 1 */
  /* SPI4 parameter configuration*/
  hspi4.Instance = SPI4;
  hspi4.Init.Mode = SPI_MODE_MASTER;
  hspi4.Init.Direction = SPI_DIRECTION_1LINE;
  hspi4.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi4.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi4.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi4.Init.NSS = SPI_NSS_SOFT;
  hspi4.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_8;
  hspi4.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi4.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi4.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi4.Init.CRCPolynomial = 0x0;
  hspi4.Init.NSSPMode = SPI_NSS_PULSE_ENABLE;
  hspi4.Init.NSSPolarity = SPI_NSS_POLARITY_LOW;
  hspi4.Init.FifoThreshold = SPI_FIFO_THRESHOLD_01DATA;
  hspi4.Init.TxCRCInitializationPattern = SPI_CRC_INITIALIZATION_ALL_ZERO_PATTERN;
  hspi4.Init.RxCRCInitializationPattern = SPI_CRC_INITIALIZATION_ALL_ZERO_PATTERN;
  hspi4.Init.MasterSSIdleness = SPI_MASTER_SS_IDLENESS_00CYCLE;
  hspi4.Init.MasterInterDataIdleness = SPI_MASTER_INTERDATA_IDLENESS_00CYCLE;
  hspi4.Init.MasterReceiverAutoSusp = SPI_MASTER_RX_AUTOSUSP_DISABLE;
  hspi4.Init.MasterKeepIOState = SPI_MASTER_KEEP_IO_STATE_DISABLE;
  hspi4.Init.IOSwap = SPI_IO_SWAP_DISABLE;
  if (HAL_SPI_Init(&hspi4) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI4_Init 2 */

  /* USER CODE END SPI4_Init 2 */

}

/**
  * @brief TIM1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM1_Init(void)
{

  /* USER CODE BEGIN TIM1_Init 0 */

  /* USER CODE END TIM1_Init 0 */

  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};
  TIM_BreakDeadTimeConfigTypeDef sBreakDeadTimeConfig = {0};

  /* USER CODE BEGIN TIM1_Init 1 */

  /* USER CODE END TIM1_Init 1 */
  htim1.Instance = TIM1;
  htim1.Init.Prescaler = 27-1;
  htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim1.Init.Period = 65535;
  htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim1.Init.RepetitionCounter = 0;
  htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_PWM_Init(&htim1) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterOutputTrigger2 = TIM_TRGO2_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim1, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCNPolarity = TIM_OCNPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  sConfigOC.OCIdleState = TIM_OCIDLESTATE_RESET;
  sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_RESET;
  if (HAL_TIM_PWM_ConfigChannel(&htim1, &sConfigOC, TIM_CHANNEL_2) != HAL_OK)
  {
    Error_Handler();
  }
  sBreakDeadTimeConfig.OffStateRunMode = TIM_OSSR_DISABLE;
  sBreakDeadTimeConfig.OffStateIDLEMode = TIM_OSSI_DISABLE;
  sBreakDeadTimeConfig.LockLevel = TIM_LOCKLEVEL_OFF;
  sBreakDeadTimeConfig.DeadTime = 0;
  sBreakDeadTimeConfig.BreakState = TIM_BREAK_DISABLE;
  sBreakDeadTimeConfig.BreakPolarity = TIM_BREAKPOLARITY_HIGH;
  sBreakDeadTimeConfig.BreakFilter = 0;
  sBreakDeadTimeConfig.Break2State = TIM_BREAK2_DISABLE;
  sBreakDeadTimeConfig.Break2Polarity = TIM_BREAK2POLARITY_HIGH;
  sBreakDeadTimeConfig.Break2Filter = 0;
  sBreakDeadTimeConfig.AutomaticOutput = TIM_AUTOMATICOUTPUT_DISABLE;
  if (HAL_TIMEx_ConfigBreakDeadTime(&htim1, &sBreakDeadTimeConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM1_Init 2 */

  /* USER CODE END TIM1_Init 2 */
  HAL_TIM_MspPostInit(&htim1);

}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  huart1.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart1.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart1.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&huart1, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&huart1, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_DisableFifoMode(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOE_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOE, LCD_CS_Pin|LCD_WR_RS_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pins : LCD_CS_Pin LCD_WR_RS_Pin */
  GPIO_InitStruct.Pin = LCD_CS_Pin|LCD_WR_RS_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/**
 * @brief Nombre del sensor detectado al arrancar, para el banner [BOOT].
 *
 * Se basa en sensor_id (no en sensor_activo) para no confundir el respaldo
 * LIS3DSH con el caso en que no se encontró ningún sensor.
 */
static const char *NombreSensor(void)
{
	switch (sensor_id)
	{
		case 1:  return "MPU6050";
		case 2:  return "LIS3DSH";
		default: return "NINGUNO";
	}
}

/**
 * @brief Imprime identificación y configuración del pipeline.
 *        Cada log de captura queda autodescriptivo.
 *        Se repite al recibir CMD:CALIB para que el log de una medición
 *        limpia indique también qué sensor está midiendo.
 */
static void ImprimirBoot(void)
{
	printf("[BOOT] fw=MONUMENTA_SPECTRA build=%s %s\r\n", __DATE__, __TIME__);
	printf("[BOOT] sensor=%s N=%d fs=%.0f K=%d ovl=%d fmax=%.0f "
			"umbral=%.6f raw=1/%lu pantalla=%u\r\n",
			NombreSensor(),
			SHM_N,
			(double)SHM_FS_HZ,
			SHM_WELCH_VENTANAS,
			SHM_SOLAPAMIENTO,
			(double)SHM_FREC_MAX_HZ,
			(double)shm_umbral_pico,
			(unsigned long)raw_decimacion,
			(unsigned int)pantalla_activa);
}

/**
 * @brief Devuelve la calibración y la línea base al estado de arranque.
 *
 * No reinicia el microcontrolador: evita que Windows reenumere el COM y
 * permite encadenar mediciones limpias desde el mismo puerto.
 */
static void Calibracion_Reiniciar(void)
{
	calibrado        = 0;
	linea_base.valida = 0;
	linea_base.n_picos = 0;

	mediciones_calib = 0;
	reinicios_calib  = 0;
	for (uint32_t m = 0; m < CALIB_MEDICIONES_MAX; m++) {
		calib_n_hist[m] = 0;
	}

	idx_muestra = 0;
	raw_contador = 0;

	/* El warm-up y el filtro HP deben repetirse: el buffer anterior
	 * contenía la excitación previa y contaminaría el primer espectro. */
	warmup_ok  = 0;
	warmup_cnt = 0;
	hp_prev_in  = -1.0f;
	hp_prev_out = 0.0f;
	memset(buffer_muestras, 0, sizeof(buffer_muestras));
	post_evento = 0;
}

/**
 * @brief Procesa un comando recibido por USB CDC (terminado en '\n').
 */
static void USB_ProcesarComando(const char *cmd)
{
	if (strncmp(cmd, "CMD:CALIB", 9) == 0)
	{
		Calibracion_Reiniciar();
		printf("[CMD] CALIB: calibracion y linea base reiniciadas\r\n");
		printf("[CMD] Se repetiran %d mediciones tras el warm-up\r\n",
				CALIB_MEDICIONES_MAX);
		/* Repetir la cabecera de configuración: una captura iniciada a mitad
		 * de sesión queda así autodescriptiva (sensor, fs, umbral, RAW). */
		ImprimirBoot();
		return;
	}

	if (strncmp(cmd, "CMD:RESET", 9) == 0)
	{
		printf("[CMD] RESET: reiniciando microcontrolador...\r\n");
		fflush(stdout);
		HAL_Delay(50);
		NVIC_SystemReset();
		return;
	}

	if (strncmp(cmd, "CMD:RAW", 7) == 0)
	{
		const char *valor = cmd + 7;
		while (*valor == ' ' || *valor == '=') valor++;

		unsigned long n = strtoul(valor, NULL, 10);
		if (n < 1)   n = 1;
		if (n > 100) n = 100;

		raw_decimacion = (uint32_t)n;
		raw_contador = 0;
		printf("[CMD] RAW: 1 de cada %lu muestras (%.1f Hz)\r\n",
				(unsigned long)raw_decimacion,
				100.0 / (double)raw_decimacion);
		return;
	}

	if (strncmp(cmd, "CMD:ESTADO", 10) == 0)
	{
		printf("[ESTADO] calibrado=%u picos_lb=%lu mediciones=%lu "
				"ciclo=%lu raw=1/%lu umbral=%.6f pantalla=%u\r\n",
				(unsigned int)calibrado,
				(unsigned long)linea_base.n_picos,
				(unsigned long)mediciones_calib,
				(unsigned long)ciclo_id,
				(unsigned long)raw_decimacion,
				(double)shm_umbral_pico,
				(unsigned int)pantalla_activa);
		return;
	}

	if (strncmp(cmd, "CMD:UMBRAL", 10) == 0)
	{
		const char *valor = cmd + 10;
		while (*valor == ' ' || *valor == '=') valor++;

		float umbral;
		if (*valor == '\0')
		{
			printf("[CMD] UMBRAL actual=%.6f g (usa CMD:UMBRAL <g> o DEF)\r\n",
					(double)shm_umbral_pico);
			return;
		}

		if (valor[0] == 'd' || valor[0] == 'D' ||
		    valor[0] == 'r' || valor[0] == 'R')
		{
			/* "DEF"/"RESET" sin número: volver al valor de shm.h */
			umbral = SHM_UMBRAL_PICO;
		}
		else
		{
			umbral = (float)strtod(valor, NULL);
		}

		umbral = SHM_SetUmbral(umbral);
		printf("[CMD] UMBRAL: %.6f g (rango %.0e..%.0e)\r\n",
				(double)umbral, (double)SHM_UMBRAL_MIN, (double)SHM_UMBRAL_MAX);
		return;
	}

	if (strncmp(cmd, "CMD:PANTALLA", 12) == 0)
	{
		const char *valor = cmd + 12;
		while (*valor == ' ' || *valor == '=') valor++;

		if (*valor == '\0')
		{
			printf("[CMD] PANTALLA actual=%u (usa CMD:PANTALLA 0|1)\r\n",
					(unsigned int)pantalla_activa);
			return;
		}

		/* Acepta 0/1 y también off/on (sin distinguir mayúsculas). */
		if (valor[0] == '0' ||
		    ((valor[0] == 'o' || valor[0] == 'O') &&
		     (valor[1] == 'f' || valor[1] == 'F')))
		{
			pantalla_activa = 0;
		}
		else
		{
			pantalla_activa = 1;
		}

		printf("[CMD] PANTALLA: %s\r\n", pantalla_activa
				? "activada (cuesta ~100 ms cada 500 ms y baja la fs real)"
				: "desactivada (muestreo a la fs nominal)");
		return;
	}

	if (strncmp(cmd, "CMD:AYUDA", 9) == 0)
	{
		printf("[CMD] Comandos: CMD:CALIB | CMD:RESET | CMD:RAW <n> | "
				"CMD:UMBRAL <g|DEF> | CMD:PANTALLA <0|1> | "
				"CMD:ESTADO | CMD:AYUDA\r\n");
		return;
	}

	printf("[CMD] Desconocido: %s (prueba CMD:AYUDA)\r\n", cmd);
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
