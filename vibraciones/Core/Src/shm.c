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


/* ── Constantes internas ───────────────────────────────── */
#define PI      3.14159265358979323846f

/* ── Buffers estáticos internos ────────────────────────── */
/*
 * Se usan buffers estáticos para evitar malloc().
 * No son reentrantes, pero en un micro sin RTOS es seguro.
 */

/* Buffer de trabajo para una ventana individual */
static float _ventana_work[SHM_N];

/* Buffer acumulador del espectro promediado */
static float _acum_mag[SHM_N / 2];
static float _acum_fase[SHM_N / 2];
static FFT_Bin _fft_bin_tmp[SHM_N / 2];   /* ← este es el que falta */

/* ── Buffer público del espectro Welch ── */
FFT_Bin shm_espectro_publico[SHM_N / 2];


/* ══════════════════════════════════════════════════════════
 *  1. VENTANA HANNING
 * ══════════════════════════════════════════════════════════
 *
 * La ventana Hanning w(n) = 0.5 * (1 - cos(2π*n / (N-1)))
 * tiene forma de campana: pesa 0 en los extremos y 1 en
 * el centro. Al multiplicar la señal por esta ventana antes
 * de la FFT, las discontinuidades en los bordes desaparecen,
 * eliminando el "spectral leakage" que ensancha los picos.
 *
 * Efecto visual:
 *   Sin ventana:  pico en 2 Hz contamina bins de 1 y 3 Hz
 *   Con Hanning:  pico en 2 Hz queda contenido en su bin
 */
void SHM_AplicarVentanaHanning(float *señal, uint32_t N)
{
	for (uint32_t i = 0; i < N; i++) {
		float w = 0.5f * (1.0f - cosf(2.0f * PI * (float)i / (float)(N - 1)));
		señal[i] *= w;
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

	printf("    [W] n_muestras=%lu n_min=%lu paso=%lu\r\n",
			(unsigned long)n_muestras,
			(unsigned long)n_min,
			(unsigned long)paso);

	if (n_muestras < n_min){
		printf("    [W] ERROR: buffer insuficiente\r\n");
		return 0;
	}

	/* Inicializar acumuladores a 0 */
	memset(_acum_mag,  0, sizeof(_acum_mag));
	memset(_acum_fase, 0, sizeof(_acum_fase));

	uint32_t ventanas_ok = 0;

	for (uint32_t v = 0; v < SHM_WELCH_VENTANAS; v++)
	{
		uint32_t t0 = HAL_GetTick();
		uint32_t offset = v * paso;

		/* ── Copiar ventana al buffer de trabajo ── */
		for (uint32_t i = 0; i < SHM_N; i++) {
			_ventana_work[i] = señal_larga[offset + i];
		}

		// Sacar la media
		float media = 0.0f;
		for (uint32_t i = 0; i < SHM_N; i++) {
			media += _ventana_work[i];
		}
		media /= (float)SHM_N;

		// Restar la media (elimina DC)
		for (uint32_t i = 0; i < SHM_N; i++) {
			_ventana_work[i] -= media;
		}


		/* ── Aplicar ventana Hanning ── */
		SHM_AplicarVentanaHanning(_ventana_work, SHM_N);

		/* ── Calcular FFT ── */
		int ret = FFT_Calcular(_ventana_work, _fft_bin_tmp,
				SHM_N, SHM_FS_HZ, NULL);

		uint32_t t1 = HAL_GetTick();
		printf("    [W] ventana %lu: FFT_ret=%d  %lu ms\r\n",
				(unsigned long)v, ret, (unsigned long)(t1 - t0));


		if (ret != 0) continue;

		/* ── Acumular magnitud ──
		 *
		 * Para la magnitud acumulamos el CUADRADO (potencia espectral).
		 * Esto es lo correcto estadísticamente en Welch: promediar
		 * potencias, no amplitudes.
		 * Al final sacamos raíz del promedio para volver a magnitud.
		 *
		 * PROBLEMA 4: No acumular fase.
		 * Promediar fases circulares en [-π, π] es problemático si varían de signo
		 * entre ventanas (e.g., -π y +π representan lo mismo físicamente).
		 * La fase no es crítica para el DI en SHM, así que se usa solo la fase
		 * de la primera ventana como referencia. */
		for (uint32_t k = 0; k < SHM_N / 2; k++) {
			float m = _fft_bin_tmp[k].magnitud;
			_acum_mag[k]  += m * m;
			/* _acum_fase[k] no se acumula; usaremos fase de ventana 0 */
		}

		ventanas_ok++;
	}

	if (ventanas_ok == 0) return 0;

	/* ── Calcular promedio final ── */
	float inv_k = 1.0f / (float)ventanas_ok;
	float escala = 1.0f / (float)(SHM_N / 2);   /* normalización de magnitud */

	for (uint32_t k = 0; k < SHM_N / 2; k++) {
		/* Raíz del promedio de potencias → magnitud promediada */
		espectro_out[k].magnitud = sqrtf(_acum_mag[k] * inv_k) * escala;
		/* PROBLEMA 4: Usar fase de la primera ventana como referencia */
		espectro_out[k].fase     = _fft_bin_tmp[k].fase;

		if (freq_bins != NULL) {
			freq_bins[k] = (float)k * SHM_FS_HZ / (float)SHM_N;
		}
	}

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
		printf("  [P] ERROR: parámetros inválidos\r\n");
		return;
	}

	printf("  [P] Iniciando detección (N_2=%lu, umbral=%.6f)...\r\n", (unsigned long)N_2, umbral);
	uint32_t tick_start = HAL_GetTick();

	/* ── ETAPA 1: Suavización ── */
	printf("  [P] Suavizando espectro...\r\n");
	_SuavizarEspectro(espectro, _espectro_suavizado, N_2, SHM_SMOOTH_WINDOW);

	/* Encontrar magnitud máxima para normalización */
	float mag_max = 1e-9f;
	for (uint32_t k = 0; k < N_2; k++) {
		if (_espectro_suavizado[k] > mag_max) {
			mag_max = _espectro_suavizado[k];
		}
	}
	printf("  [P] mag_max=%.8f\r\n", mag_max);

	/* ── ETAPA 2: Búsqueda de candidatos ── */
	printf("  [P] Buscando candidatos...\r\n");
	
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
		
		float freq_hz = (float)k * fs_hz / (float)(2 * N_2);
		float prom_min = mag_max * SHM_PEAK_PROMINENCE_MIN;
		printf("  [DBG] k=%lu f=%.2fHz m=%.8f snr=%.2f | umbral=%.8f(OK:%u) snr_limit=%.2f(OK:%u) prom=%.8f(OK:%u)\r\n",
				(unsigned long)k, freq_hz, m, snr, 
				umbral, (unsigned int)(m > umbral),
				SHM_SNR_LOCAL_FACTOR, (unsigned int)(snr > SHM_SNR_LOCAL_FACTOR),
				prom_min, (unsigned int)(m > prom_min));
		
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
	printf("  [P] Total candidatos: %lu\r\n", (unsigned long)n_candidatos);

	if (n_candidatos == 0) {
		printf("  [P] Sin candidatos detectados\r\n");
		uint32_t elapsed = HAL_GetTick() - tick_start;
		printf("  [P] Detección completada en %lu ms\r\n", (unsigned long)elapsed);
		return;
	}

	/* ── ETAPA 4: Filtrado de distancia mínima ── */
	printf("  [P] Ordenando y filtrando...\r\n");
	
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
	printf("  [P] Detección completada: %lu picos aceptados en %lu ms\r\n",
			(unsigned long)*n_picos, (unsigned long)elapsed);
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
		float m_ref = lb->picos[r].magnitud;

		/* Buscar el pico actual más cercano a f_ref */
		float dist_min = 1e10f;
		float f_cercano = f_ref;
		float m_cercano = 0.0f;

		for (uint32_t a = 0; a < n_picos; a++) {
			float dist = fabsf(picos[a].frecuencia_hz - f_ref);
			if (dist < dist_min) {
				dist_min   = dist;
				f_cercano  = picos[a].frecuencia_hz;
				m_cercano  = picos[a].magnitud;
			}
		}

		/* DI de frecuencia */
		float di_freq = fabsf(f_cercano - f_ref) / f_ref;

		/* DI de magnitud (cambio relativo de amplitud) */
		float di_mag = 0.0f;
		if (m_ref > 1e-6f) {
			di_mag = fabsf(m_cercano - m_ref) / m_ref;
		}

		/* DI combinado: máximo entre ambos */
		float di_modo = (di_freq > di_mag) ? di_freq : di_mag;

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

int SHM_Procesar(float *señal_larga, uint32_t n_muestras,
		const SHM_LineaBase *lb, SHM_Resultado *resultado)
{
	uint32_t t0, t1;

	/* ── Paso 1: Welch ── */
	t0 = HAL_GetTick();
	printf("  [W] Iniciando Welch...\r\n");

	uint32_t ventanas = SHM_Welch(señal_larga, n_muestras,
			shm_espectro_publico, NULL);
	t1 = HAL_GetTick();
	printf("  [W] Welch termino: %lu ventanas en %lu ms\r\n",
			(unsigned long)ventanas, (unsigned long)(t1 - t0));

	if (ventanas == 0) {
		printf("  [W] ERROR: ventanas=0\r\n");
		return -1;
	}

	/* ── Paso 2: Detectar picos ── */
	t0 = HAL_GetTick();
	printf("  [P] Detectando picos...\r\n");

	SHM_DetectarPicos(shm_espectro_publico, SHM_N / 2, SHM_FS_HZ,
			SHM_UMBRAL_PICO,
			resultado->picos, &resultado->n_picos);

	t1 = HAL_GetTick();
	printf("  [P] Picos: %lu encontrados en %lu ms\r\n",
			(unsigned long)resultado->n_picos, (unsigned long)(t1 - t0));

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
