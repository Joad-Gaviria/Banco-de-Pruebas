/*
 * smh.c
 *
 *  Created on: 8/04/2026
 *      Author: joadj
 *
 * =========================================================
 *  shm.c  —  Structural Health Monitoring
 *
 *  Implementación de:
 *    1. Ventana Hanning
 *    2. Método de Welch (promediado de espectros)
 *    3. Detección de picos modales
 *    4. Línea base y Damage Index
 * ========================================================= */

#include <string.h>   /* memcpy, memset */
#include <math.h>     /* fabsf           */
#include <shm.h>
#include <stdio.h>
#include "stm32h7xx_hal.h"
#include "arm_math.h" /* arm_mean_f32, arm_mult_f32, ... (define PI) */


/* ── Depuración ────────────────────────────────────────── */
/*
 * 0 = no enviar una línea [DBG] por cada bin candidato. Son decenas de
 * líneas de ~120 B por espectro y, sumadas al RAW a 100 Hz, pueden saturar
 * el CDC y hacer perder líneas del espectro. Poner a 1 solo en banco.
 */
#ifndef SHM_DEBUG_DETALLE
#define SHM_DEBUG_DETALLE  0
#endif

/* ── Buffers estáticos internos ────────────────────────── */
/*
 * Se usan buffers estáticos para evitar malloc().
 * No son reentrantes, pero en un micro sin RTOS es seguro.
 */

/* Buffer de trabajo para una ventana individual */
static float _ventana_work[SHM_N];

/* Potencia (magnitud²) de la ventana en curso, para arm_add_f32 */
static float _pot_ventana[SHM_N / 2];

/* Buffer acumulador del espectro promediado */
static float _acum_mag[SHM_N / 2];
static float _acum_fase[SHM_N / 2];       /* fase de la primera ventana */
static FFT_Bin _fft_bin_tmp[SHM_N / 2];   /* salida de FFT_Calcular por ventana */

/* Ventana Hanning precalculada una sola vez con arm_hanning_f32() */
static float   _hanning[SHM_N];
static uint8_t _hanning_lista = 0;

/* ── Buffer público del espectro Welch ── */
FFT_Bin shm_espectro_publico[SHM_N / 2];


/* ══════════════════════════════════════════════════════════
 *  1. VENTANA HANNING
 * ══════════════════════════════════════════════════════════
 *
 * La ventana Hanning w(n) = 0.5 * (1 - cos(2π*n / N))
 * tiene forma de campana: pesa 0 en los extremos y 1 en
 * el centro. Al multiplicar la señal por esta ventana antes
 * de la FFT, las discontinuidades en los bordes desaparecen,
 * eliminando el "spectral leakage" que ensancha los picos.
 *
 * Efecto visual:
 *   Sin ventana:  pico en 2 Hz contamina bins de 1 y 3 Hz
 *   Con Hanning:  pico en 2 Hz queda contenido en su bin
 *
 * La ventana la genera arm_hanning_f32() una sola vez (2πn/N, la
 * definición canónica de CMSIS) y se aplica con arm_mult_f32().
 * Antes se usaba 2πn/(N-1) con cosf() por muestra; la diferencia en
 * la forma de la ventana es <0.1 % y no desplaza bins.
 */
void SHM_AplicarVentanaHanning(float *señal, uint32_t N)
{
	if (N == SHM_N) {
		if (!_hanning_lista) {
			arm_hanning_f32(_hanning, SHM_N);
			_hanning_lista = 1;
		}
		arm_mult_f32(señal, _hanning, señal, SHM_N);
		return;
	}

	/* Tamaño no previsto: misma fórmula que arm_hanning_f32 (2πn/N) */
	for (uint32_t i = 0; i < N; i++) {
		señal[i] *= 0.5f * (1.0f - cosf(2.0f * PI * (float)i / (float)N));
	}
}

/* ══════════════════════════════════════════════════════════
 *  2. MÉTODO DE WELCH
 * ══════════════════════════════════════════════════════════
 *
 * Problema con una sola FFT:
 *   El espectro de una ventana corta tiene mucha varianza
 *   estadística — los picos "bailan" de medición en medición
 *   aunque la señal no cambie. Esto haría falsas alarmas en SHM.
 *
 * Solución — Welch 1967:
 *   1. Dividir la señal en K ventanas solapadas al 50%
 *   2. Aplicar Hanning a cada ventana
 *   3. Calcular FFT de cada ventana
 *   4. Promediar las magnitudes al cuadrado (densidad espectral)
 *
 * El solapamiento al 50% recupera la información "perdida"
 * por la ventana Hanning en los bordes, sin duplicar el costo
 * de captura (cada nueva ventana solo necesita N/2 muestras nuevas).
 *
 * Reducción de varianza: factor 1/K en la varianza del estimador,
 * equivale a reducir ruido en sqrt(K).
 * Con K=8: ruido reducido al 35% del original.
 *
 * Longitud de buffer necesaria con solapamiento del 50%:
 *   n = N + (K-1) * (N/2)  =  N * (1 + (K-1)/2)
 *   Con N=512, K=8: n = 512 + 7*256 = 2304 muestras
 */

uint32_t SHM_LongitudBufferWelch(void)
{
	uint32_t paso = SHM_N * (100 - SHM_SOLAPAMIENTO) / 100;  /* 256 muestras */
	return SHM_N + (SHM_WELCH_VENTANAS - 1) * paso;
}

uint32_t SHM_Welch(const float *señal_larga, uint32_t n_muestras,
		FFT_Bin *espectro_out, float *freq_bins)
{
	uint32_t paso = SHM_N * (100 - SHM_SOLAPAMIENTO) / 100;
	uint32_t n_min = SHM_LongitudBufferWelch();

	if (n_muestras < n_min){
		printf("[W] ERROR: buffer insuficiente (n=%lu, minimo=%lu)\r\n",
				(unsigned long)n_muestras, (unsigned long)n_min);
		return 0;
	}

	/* Inicializar acumuladores a 0 */
	memset(_acum_mag,  0, sizeof(_acum_mag));
	memset(_acum_fase, 0, sizeof(_acum_fase));

	uint32_t ventanas_ok = 0;
	uint32_t ms_total = 0;
	uint32_t ms_max   = 0;
	uint32_t t_welch0 = HAL_GetTick();

	for (uint32_t v = 0; v < SHM_WELCH_VENTANAS; v++)
	{
		uint32_t t0 = HAL_GetTick();
		uint32_t offset = v * paso;

		/* ── Copiar ventana al buffer de trabajo ── */
		memcpy(_ventana_work, &señal_larga[offset], SHM_N * sizeof(float));

		/* ── Sacar la media y restarla (elimina DC) ── */
		float media = 0.0f;
		arm_mean_f32(_ventana_work, SHM_N, &media);
		arm_offset_f32(_ventana_work, -media, _ventana_work, SHM_N);

		/* ── Aplicar ventana Hanning ── */
		SHM_AplicarVentanaHanning(_ventana_work, SHM_N);

		/* ── Calcular FFT (CMSIS-DSP dentro de FFT_CalcularEspectro) ──
		 * La fase solo se usa de la primera ventana; en las demás se omite
		 * para no pagar un arm_atan2_f32 por bin. */
		int calcular_fase = (ventanas_ok == 0);
		int ret = FFT_CalcularEspectro(_ventana_work, _fft_bin_tmp,
				SHM_N, SHM_FS_HZ, NULL, calcular_fase);

		uint32_t ms_ventana = HAL_GetTick() - t0;
		ms_total += ms_ventana;
		if (ms_ventana > ms_max) ms_max = ms_ventana;

		if (ret != 0) continue;

		/* ── Acumular magnitud ──
		 *
		 * Para la magnitud acumulamos el CUADRADO (potencia espectral).
		 * Esto es lo correcto estadísticamente en Welch: promediar
		 * potencias, no amplitudes.
		 * Al final sacamos raíz del promedio para volver a magnitud.
		 *
		 * No se acumula fase: promediar fases circulares en [-π, π] es
		 * problemático si varían de signo entre ventanas. La fase no es
		 * crítica para el DI, así que se guarda la de la primera ventana. */
		if (calcular_fase) {
			for (uint32_t k = 0; k < SHM_N / 2; k++) {
				_acum_fase[k] = _fft_bin_tmp[k].fase;
			}
		}

		for (uint32_t k = 0; k < SHM_N / 2; k++) {
			float m = _fft_bin_tmp[k].magnitud;
			_pot_ventana[k] = m * m;
		}
		arm_add_f32(_acum_mag, _pot_ventana, _acum_mag, SHM_N / 2);

		ventanas_ok++;
	}

	if (ventanas_ok == 0) {
		printf("[W] ERROR: ninguna ventana valida\r\n");
		return 0;
	}

	/* ── Calcular promedio final ── */
	float inv_k = 1.0f / (float)ventanas_ok;
	float escala = 1.0f / (float)(SHM_N / 2);   /* normalización de magnitud */

	/* Potencia media por bin (arm_scale_f32: in-place) */
	arm_scale_f32(_acum_mag, inv_k, _acum_mag, SHM_N / 2);

	for (uint32_t k = 0; k < SHM_N / 2; k++) {
		/* Raíz del promedio de potencias → magnitud promediada */
		float mag = 0.0f;
		arm_sqrt_f32(_acum_mag[k], &mag);
		espectro_out[k].magnitud = mag * escala;
		/* Fase de la primera ventana como referencia */
		espectro_out[k].fase     = _acum_fase[k];

		if (freq_bins != NULL) {
			freq_bins[k] = (float)k * SHM_FS_HZ / (float)SHM_N;
		}
	}

	/* Una sola línea por Welch (antes eran 6). El tiempo total incluye
	 * copia, media, ventana, FFT y acumulación de las K ventanas. */
	printf("[W] Welch: n=%lu n_min=%lu paso=%lu | %lu ventanas, %lu ms total, "
			"%.1f ms/ventana (max %lu)\r\n",
			(unsigned long)n_muestras,
			(unsigned long)n_min,
			(unsigned long)paso,
			(unsigned long)ventanas_ok,
			(unsigned long)(HAL_GetTick() - t_welch0),
			(double)ms_total / (double)ventanas_ok,
			(unsigned long)ms_max);

	return ventanas_ok;
}

/* ══════════════════════════════════════════════════════════
 *  3. DETECCIÓN DE PICOS MODALES (MEJORADA)
 * ══════════════════════════════════════════════════════════
 *
 * Algoritmo robusto con 4 etapas:
 * 
 * ETAPA 1: SUAVIZACIÓN
 *   Aplicar filtro de media móvil (ventana de 5 bins) para eliminar
 *   variaciones aleatorias de alta frecuencia en el espectro.
 *   Esto reduce falsos picos causados por ruido blanco.
 *
 * ETAPA 2: BÚSQUEDA DE CANDIDATOS
 *   Identificar máximos locales: bins donde magnitud[k] > vecinos.
 *   El radio de búsqueda es SHM_LOCAL_RADIUS bins a cada lado.
 *
 * ETAPA 3: VALIDACIÓN LOCAL (SNR)
 *   Para cada candidato, calcular relación señal-ruido (SNR) local:
 *     SNR = pico / (promedio de bins circundantes + 1e-9)
 *   El pico debe cumplir: SNR > SHM_SNR_LOCAL_FACTOR (típicamente 2.5)
 *   Esto garantiza que no es solo ruido elemental.
 *
 * ETAPA 4: DISTANCIA MÍNIMA Y ORDENAMIENTO
 *   Si dos picos están más cerca de SHM_MIN_PEAK_DIST bins,
 *   mantener solo el de mayor magnitud (evita clusters falsos).
 *   Ordenar por magnitud descendente.
 *
 * Ventajas vs algoritmo anterior:
 *   ✓ Menos falsos positivos por ruido
 *   ✓ Mejor localización de frecuencia (menos sensible a un bin ruidoso)
 *   ✓ Adapta a nivel de ruido variable (SNR local)
 *   ✓ Picos reales más fáciles de distinguir de ruido
 */

/* Buffer para espectro suavizado */
static float _espectro_suavizado[SHM_N / 2];

/* Buffer de candidatos (antes de filtrado de distancia) */
typedef struct {
	uint32_t idx;
	float    mag;
	float    snr_local;
} _CandidatoPico;

static _CandidatoPico _candidatos[SHM_MAX_PICOS * 2];

/**
 * @brief Suaviza el espectro usando media móvil (versión segura).
 * @param espectro_in   Espectro original
 * @param espectro_out  Espectro suavizado (puede ser el mismo)
 * @param N_2           Número de bins
 * @param window_size   Tamaño de ventana de suavización (debe ser impar)
 */
static void _SuavizarEspectro(const FFT_Bin *espectro_in, float *espectro_out, 
		uint32_t N_2, uint32_t window_size)
{
	if (N_2 < 3) {
		for (uint32_t k = 0; k < N_2; k++) {
			espectro_out[k] = espectro_in[k].magnitud;
		}
		return;
	}
	
	uint32_t radio = window_size / 2;
	
	for (uint32_t k = 0; k < N_2; k++) {
		float suma = 0.0f;
		uint32_t cuenta = 0;
		
		/* Límites seguros */
		uint32_t k_min = (k > radio) ? (k - radio) : 0;
		uint32_t k_max = (k + radio < N_2) ? (k + radio) : (N_2 - 1);
		
		for (uint32_t kk = k_min; kk <= k_max; kk++) {
			suma += espectro_in[kk].magnitud;
			cuenta++;
		}
		
		espectro_out[k] = (cuenta > 0) ? (suma / (float)cuenta) : espectro_in[k].magnitud;
	}
}

/**
 * @brief Calcula el SNR local alrededor de un bin (versión segura).
 * @param espectro      Espectro (sin suavizar, para medir ruido real)
 * @param idx           Índice del bin candidato
 * @param N_2           Número de bins
 * @param radius        Radio de búsqueda para ruido de fondo
 * @return SNR = magnitud_central / (ruido_local + 1e-9)
 */
static float _CalcularSNRLocal(const FFT_Bin *espectro, uint32_t idx,
		uint32_t N_2, uint32_t radius)
{
	if (idx >= N_2) return 0.0f;
	
	float mag_central = espectro[idx].magnitud;
	
	/* Calcular media de ruido en bins circundantes (excluyendo el central) */
	float suma_ruido = 0.0f;
	uint32_t cuenta = 0;
	
	uint32_t idx_min = (idx > radius) ? (idx - radius) : 0;
	uint32_t idx_max = (idx + radius < N_2) ? (idx + radius) : (N_2 - 1);
	
	for (uint32_t kk = idx_min; kk <= idx_max; kk++) {
		if (kk != idx) {
			suma_ruido += espectro[kk].magnitud;
			cuenta++;
		}
	}
	
	float ruido_local = (cuenta > 0) ? (suma_ruido / (float)cuenta) : 1e-9f;
	return mag_central / (ruido_local + 1e-9f);
}

void SHM_DetectarPicos(const FFT_Bin *espectro, uint32_t N_2,
		float fs_hz, float umbral,
		SHM_Pico *picos_out, uint32_t *n_picos)
{
	*n_picos = 0;
	
	if (N_2 < 8 || !espectro || !picos_out) {
		printf("[P] ERROR: parametros invalidos\r\n");
		return;
	}

	uint32_t tick_start = HAL_GetTick();

	/* ── ETAPA 1: Suavización ── */
	_SuavizarEspectro(espectro, _espectro_suavizado, N_2, SHM_SMOOTH_WINDOW);

	/* Encontrar magnitud máxima para normalización */
	float mag_max = 1e-9f;
	for (uint32_t k = 0; k < N_2; k++) {
		if (_espectro_suavizado[k] > mag_max) {
			mag_max = _espectro_suavizado[k];
		}
	}

	/* ── ETAPA 2: Búsqueda de candidatos ── */
	
	uint32_t k_max = (uint32_t)(SHM_FREC_MAX_HZ * (float)(2 * N_2) / fs_hz);
	if (k_max >= N_2 - 1) k_max = N_2 - 2;
	if (k_max <= SHM_LOCAL_RADIUS + 1) k_max = SHM_LOCAL_RADIUS + 2;
	
	uint32_t n_candidatos = 0;
	uint32_t iteraciones = 0;

	for (uint32_t k = SHM_LOCAL_RADIUS + 1; k < k_max; k++, iteraciones++)
	{
		/* Protección contra loops infinitos */
		if (iteraciones > N_2 * 2) {
			printf("  [P] WARNING: iteraciones excesivas, rompiendo loop\r\n");
			break;
		}

		float m = _espectro_suavizado[k];

		/* Verificar que es máximo local en el espectro suavizado */
		uint8_t es_maximo = 1;
		for (uint32_t r = 1; r <= SHM_LOCAL_RADIUS; r++) {
			if (k < r || m <= _espectro_suavizado[k - r]) {
				es_maximo = 0;
				break;
			}
			if (k + r >= N_2 || m <= _espectro_suavizado[k + r]) {
				es_maximo = 0;
				break;
			}
		}

		if (!es_maximo) continue;

		/* ── ETAPA 3: Validación SNR local ── */
		float snr = _CalcularSNRLocal(espectro, k, N_2, SHM_SNR_RADIUS);

		/* Criterios de aceptación:
		 * 1. Supera umbral mínimo
		 * 2. SNR local aceptable
		 * 3. Prominencia mínima respecto a máximo global */

#if SHM_DEBUG_DETALLE
		float freq_hz  = (float)k * fs_hz / (float)(2 * N_2);
		float prom_min = mag_max * SHM_PEAK_PROMINENCE_MIN;
		printf("  [DBG] k=%lu f=%.2fHz m=%.8f snr=%.2f | umbral=%.8f(OK:%u) snr_limit=%.2f(OK:%u) prom=%.8f(OK:%u)\r\n",
				(unsigned long)k, freq_hz, m, snr, 
				umbral, (unsigned int)(m > umbral),
				SHM_SNR_LOCAL_FACTOR, (unsigned int)(snr > SHM_SNR_LOCAL_FACTOR),
				prom_min, (unsigned int)(m > prom_min));
#endif
		
		if (m > umbral && 
		    snr > SHM_SNR_LOCAL_FACTOR &&
		    m > mag_max * SHM_PEAK_PROMINENCE_MIN)
		{
			if (n_candidatos < SHM_MAX_PICOS * 2) {
				_candidatos[n_candidatos].idx = k;
				_candidatos[n_candidatos].mag = m;
				_candidatos[n_candidatos].snr_local = snr;
				n_candidatos++;
				printf("  [P]   candidato %lu: k=%lu mag=%.8f snr=%.2f\r\n",
						(unsigned long)n_candidatos, (unsigned long)k, m, snr);
			}
		}
	}

	if (n_candidatos == 0) {
		printf("[P] Deteccion: N_2=%lu mag_max=%.8f candidatos=0 picos=0 %lu ms\r\n",
				(unsigned long)N_2, (double)mag_max,
				(unsigned long)(HAL_GetTick() - tick_start));
		return;
	}

	/* Ordenar candidatos por magnitud descendente (Bubble sort seguro) */
	for (uint32_t i = 0; i < n_candidatos - 1; i++) {
		for (uint32_t j = 0; j < n_candidatos - i - 1; j++) {
			if (j + 1 >= n_candidatos) break;  /* Extra safety */
			if (_candidatos[j].mag < _candidatos[j + 1].mag) {
				_CandidatoPico tmp = _candidatos[j];
				_candidatos[j] = _candidatos[j + 1];
				_candidatos[j + 1] = tmp;
			}
		}
	}

	/* Aceptar candidatos respetando distancia mínima */
	uint8_t aceptado[SHM_MAX_PICOS * 2];
	memset(aceptado, 1, sizeof(aceptado));

	for (uint32_t i = 0; i < n_candidatos; i++) {
		if (!aceptado[i]) continue;

		uint32_t idx_i = _candidatos[i].idx;

		/* Rechazar candidatos muy cercanos (posteriores) */
		for (uint32_t j = i + 1; j < n_candidatos; j++) {
			if (j >= SHM_MAX_PICOS * 2) break;  /* Extra safety */
			
			uint32_t idx_j = _candidatos[j].idx;
			uint32_t dist = (idx_i > idx_j) ? (idx_i - idx_j) : (idx_j - idx_i);
			
			if (dist < SHM_MIN_PEAK_DIST) {
				aceptado[j] = 0;
			}
		}
	}

	/* Guardar picos aceptados */
	for (uint32_t i = 0; i < n_candidatos && *n_picos < SHM_MAX_PICOS; i++) {
		if (!aceptado[i]) continue;
		if (i >= SHM_MAX_PICOS * 2) break;  /* Extra safety */

		uint32_t k = _candidatos[i].idx;
		if (k >= N_2) break;  /* Extra safety */
		
		picos_out[*n_picos].frecuencia_hz = (float)k * fs_hz / (float)(2 * N_2);
		picos_out[*n_picos].magnitud      = espectro[k].magnitud;
		picos_out[*n_picos].fase          = espectro[k].fase;
		(*n_picos)++;
	}

	uint32_t elapsed = HAL_GetTick() - tick_start;
	printf("[P] Deteccion: N_2=%lu mag_max=%.8f candidatos=%lu picos=%lu %lu ms\r\n",
			(unsigned long)N_2, (double)mag_max,
			(unsigned long)n_candidatos,
			(unsigned long)*n_picos,
			(unsigned long)elapsed);
}

/* ══════════════════════════════════════════════════════════
 *  4. LÍNEA BASE
 * ══════════════════════════════════════════════════════════
 *
 * La línea base es el "estado sano" de referencia.
 * Se graba una sola vez cuando se instala el sistema y el
 * edificio está en condiciones normales.
 *
 * En una implementación completa, esta estructura debería
 * guardarse en memoria no volátil (Flash interna del H723
 * o EEPROM externa) para que sobreviva reinicios del micro.
 */
void SHM_GrabarLineaBase(SHM_LineaBase *lb,
		const SHM_Pico *picos, uint32_t n_picos)
{
	lb->n_picos = (n_picos > SHM_MAX_PICOS) ? SHM_MAX_PICOS : n_picos;

	for (uint32_t i = 0; i < lb->n_picos; i++) {
		lb->picos[i] = picos[i];
	}

	lb->valida = 1;
}

/* ══════════════════════════════════════════════════════════
 *  5. DAMAGE INDEX
 * ══════════════════════════════════════════════════════════
 *
 * El Damage Index (DI) cuantifica cuánto se desplazaron
 * las frecuencias modales respecto a la línea base.
 *
 * Fundamento físico:
 *   La frecuencia natural de un modo es f = (1/2π) * sqrt(K/M)
 *   donde K es la rigidez y M la masa.
 *   Si hay daño → K disminuye → f disminuye.
 *   Un desplazamiento de frecuencia del 5% indica daño significativo
 *   en la mayoría de los estándares de SHM (ISO 13822, FEMA P-58).
 *
 * Algoritmo:
 *   Para cada pico modal de la línea base (f_ref):
 *     1. Buscar el pico más cercano en la medición actual (f_act)
 *     2. Calcular DI_modo = |f_act - f_ref| / f_ref
 *   DI global = max(DI_modo) sobre todos los modos
 *
 * El DI global representa el modo más afectado.
 */
float SHM_CalcularDamageIndex(const SHM_LineaBase *lb,
		const SHM_Pico *picos, uint32_t n_picos)
{
	if (!lb || !lb->valida || lb->n_picos == 0 || n_picos == 0) return 0.0f;

	float di_global = 0.0f;

	for (uint32_t r = 0; r < lb->n_picos; r++)
	{
		float f_ref = lb->picos[r].frecuencia_hz;

		/* Buscar el pico actual más cercano a f_ref */
		float dist_min = 1e10f;
		float f_cercano = f_ref;

		for (uint32_t a = 0; a < n_picos; a++) {
			float dist = fabsf(picos[a].frecuencia_hz - f_ref);
			if (dist < dist_min) {
				dist_min   = dist;
				f_cercano  = picos[a].frecuencia_hz;
			}
		}

		/* DI del modo: solo desplazamiento de frecuencia.
		 * La magnitud NO entra en el DI (ver docs/dsp-pipeline.md §7):
		 * el DI mide cambios de rigidez/masa, no de amplitud de excitación. */
		float di_modo = fabsf(f_cercano - f_ref) / f_ref;

		/* Actualizar el máximo global */
		if (di_modo > di_global) {
			di_global = di_modo;
		}
	}

	return di_global;
}

/* ══════════════════════════════════════════════════════════
 *  6. PIPELINE COMPLETO
 * ══════════════════════════════════════════════════════════ */

/* Umbral efectivo: arranca en el valor calibrado de shm.h y se puede cambiar
 * en caliente (CMD:UMBRAL) para poder calibrar en reposo, donde el fondo
 * (1e-4–1e-3 g) queda por debajo de los 0.002 g de fábrica. */
float shm_umbral_pico = SHM_UMBRAL_PICO;

float SHM_SetUmbral(float g)
{
	if (g < SHM_UMBRAL_MIN) g = SHM_UMBRAL_MIN;
	if (g > SHM_UMBRAL_MAX) g = SHM_UMBRAL_MAX;
	shm_umbral_pico = g;
	return shm_umbral_pico;
}

int SHM_Procesar(float *señal_larga, uint32_t n_muestras,
		const SHM_LineaBase *lb, SHM_Resultado *resultado)
{
	/* ── Paso 1: Welch (SHM_Welch imprime su propia linea [W]) ── */
	uint32_t ventanas = SHM_Welch(señal_larga, n_muestras,
			shm_espectro_publico, NULL);

	if (ventanas == 0) {
		printf("[W] ERROR: ventanas=0\r\n");
		return -1;
	}

	/* ── Paso 2: Detectar picos (SHM_DetectarPicos imprime su [P]) ── */
	SHM_DetectarPicos(shm_espectro_publico, SHM_N / 2, SHM_FS_HZ,
			shm_umbral_pico,
			resultado->picos, &resultado->n_picos);

	/* ── Paso 3: Damage Index ── */
	resultado->damage_index = SHM_CalcularDamageIndex(lb, resultado->picos, resultado->n_picos);

	/* ── Paso 4: Estado ── */
	if (resultado->damage_index < SHM_DI_NORMAL) {
		resultado->estado = SHM_ESTADO_SANO;
	} else if (resultado->damage_index < SHM_DI_ALERTA) {
		resultado->estado = SHM_ESTADO_VIGILAR;
	} else {
		resultado->estado = SHM_ESTADO_ALERTA;
	}
	return 0;
}
