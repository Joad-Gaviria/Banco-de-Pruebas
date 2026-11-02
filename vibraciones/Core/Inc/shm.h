/*
 * smh.h
 *
 *  Created on: 8/04/2026
 *      Author: joadj
 */

#ifndef INC_SHM_H_
#define INC_SHM_H_


/* =========================================================
 *  shm.h  —  Structural Health Monitoring
 *
 *  Módulos incluidos:
 *    1. Ventana Hanning
 *    2. Promediado de espectros (método de Welch)
 *    3. Detección de picos modales
 *    4. Línea base y Damage Index
 *
 *  Dependencia: fft_analysis (envoltorio de CMSIS-DSP arm_rfft_fast_f32)
 * ========================================================= */

/*
 * OJO: FFT_Calcular()/FFT_CalcularEspectro() son in-place (la RFFT de ARM
 * reordena y transforma el buffer de entrada). SHM_Welch() copia cada
 * ventana en _ventana_work antes de llamarlas, pero nadie debe pasarles
 * directamente el buffer de captura si necesita conservar las muestras.
 */
#include "fft_analysis.h"
#include <stdint.h>


/* ── Configuración del sistema ─────────────────────────── */

/* Frecuencia de muestreo del acelerómetro en Hz.
 * Para edificios: las frecuencias modales suelen estar
 * entre 0.5 Hz y 20 Hz, así que 100 Hz es más que suficiente.
 * Ajusta según tu sensor. */
#define SHM_FS_HZ   100.0f

/* Tamaño de cada ventana FFT (potencia de 2).
 * Con fs=200 Hz y N=512: resolución = 200/512 ≈ 0.39 Hz/bin
 * Suficiente para distinguir modos estructurales. */
#define SHM_N               512

/* Número de ventanas a promediar (método Welch).
 * OPTIMIZADO para golpes transitorios de mesa (corta duración).
 * 4 ventanas = ~5 segundos a 100Hz, concentra energía de picos puntuales.
 * 8 ventanas diluía la energía en ventanas vacías. */
#define SHM_WELCH_VENTANAS  4

/* Solapamiento entre ventanas consecutivas (porcentaje).
 * 50% es el estándar — equilibrio entre resolución y velocidad. */
#define SHM_SOLAPAMIENTO    50

/* Número máximo de picos modales a detectar */
#define SHM_MAX_PICOS       10

/* Umbral mínimo de magnitud para considerar un pico válido.
 * CALIBRADO a partir del espectro observado: ruido ~0.003 g → umbral 0.002f
 * Ajustado para detectar picos de golpes débiles sin aceptar ruido puro.
 * Es solo el valor de ARRANQUE: el umbral efectivo vive en la variable
 * shm_umbral_pico y se cambia en caliente con CMD:UMBRAL <g>. */
#define SHM_UMBRAL_PICO    0.002f

/* Límites del umbral efectivo que acepta SHM_SetUmbral(). */
#define SHM_UMBRAL_MIN     1e-6f
#define SHM_UMBRAL_MAX     0.1f

/* Umbral efectivo de detección de picos (g), modificable en ejecución.
 * En reposo el fondo está en 1e-4–1e-3 g, así que 0.002 g solo deja pasar
 * golpes; para calibrar sin excitar la estructura hay que bajarlo. */
extern float shm_umbral_pico;

/* Máxima frecuencia de interés para detección de picos modales (en Hz).
 * Para edificios típicos (frecuencias 0.5–20 Hz), 20 Hz es apropiado.
 * Evita hardcoding en SHM_DetectarPicos y se adapta a cambios de SHM_N o SHM_FS_HZ */
#define SHM_FREC_MAX_HZ    20.0f

/* ── Parámetros mejorados de detección de picos ── */
/* Ancho de ventana de suavización (debe ser impar, típicamente 3-5).
 * OPTIMIZADO a 3 bins: mínimo suavizado para no destruir picos estrechos de golpes. */
#define SHM_SMOOTH_WINDOW   3

/* Número de bins para identificar máximo local (radio pequeño para precisión) */
#define SHM_LOCAL_RADIUS    2

/* Número de bins para calcular SNR (radio amplio para medir ruido de fondo real) */
#define SHM_SNR_RADIUS      12

/* Distancia mínima entre picos en bins (evita duplicados muy cercanos) */
#define SHM_MIN_PEAK_DIST   4

/* Factor de relación señal-ruido local: pico debe superar por este factor
 * el promedio de ruido local (radio amplio SHM_SNR_RADIUS).
 * 1.8f: conservador pero detecta señales legítimas sobre fondo. */
#define SHM_SNR_LOCAL_FACTOR  1.8f

/* Factor de relación respecto a magnitud máxima del espectro.
 * 10%: pico debe ser al menos 1/10 del máximo global. */
#define SHM_PEAK_PROMINENCE_MIN  0.10f

/* Umbrales del Damage Index
 *  < DI_NORMAL  : estructura sana
 *  < DI_ALERTA  : cambio moderado, vigilar
 *  >= DI_ALERTA : posible daño estructural */
#define SHM_DI_NORMAL       0.02f   /* 2%  */
#define SHM_DI_ALERTA       0.05f   /* 5%  */

/* ── Estructuras de datos ──────────────────────────────── */

/* Estado de salud calculado en una medición */
typedef enum {
    SHM_ESTADO_SANO    = 0,
    SHM_ESTADO_VIGILAR = 1,
    SHM_ESTADO_ALERTA  = 2
} SHM_Estado;

/* Información de un pico modal detectado */
typedef struct {
    float    frecuencia_hz;   /* Frecuencia del pico                    */
    float    magnitud;        /* Amplitud del pico (normalizada)        */
    float    fase;            /* Fase en radianes                       */
} SHM_Pico;

/* Línea base — snapshot del edificio cuando está sano */
typedef struct {
    SHM_Pico picos[SHM_MAX_PICOS];   /* Picos modales de referencia    */
    uint32_t n_picos;                /* Cuántos picos se encontraron    */
    uint8_t  valida;                 /* 1 si la línea base fue grabada  */
} SHM_LineaBase;

/* Resultado completo de una medición SHM */
typedef struct {
    SHM_Pico   picos[SHM_MAX_PICOS]; /* Picos detectados en esta medición */
    uint32_t   n_picos;              /* Cantidad de picos detectados       */
    float      damage_index;         /* DI global (peor modo detectado)    */
    SHM_Estado estado;               /* Diagnóstico de salud               */
} SHM_Resultado;

/* ── API ───────────────────────────────────────────────── */

/**
 * @brief  Aplica ventana Hanning in-place sobre una señal.
 *
 *   La ventana reduce el spectral leakage multiplicando cada
 *   muestra por un peso que va de 0 en los extremos a 1 en
 *   el centro. Imprescindible antes de la FFT en SHM.
 *
 * @param  señal  Buffer de N muestras float (se modifica).
 * @param  N      Número de muestras.
 */
void SHM_AplicarVentanaHanning(float *señal, uint32_t N);

/**
 * @brief  Calcula el espectro promediado por el método de Welch.
 *
 *   Divide la señal en ventanas solapadas, calcula la FFT de
 *   cada una, y promedia las magnitudes. Esto reduce el ruido
 *   estadístico sin perder resolución en frecuencia.
 *
 * @param  señal_larga   Buffer con todas las muestras capturadas.
 *                       Longitud mínima: SHM_N * (1 + (SHM_WELCH_VENTANAS-1)
 *                       * (1 - SHM_SOLAPAMIENTO/100))
 *                       Usar SHM_LongitudBufferWelch() para calcularla.
 * @param  n_muestras    Longitud real del buffer señal_larga.
 * @param  espectro_out  Buffer de salida con SHM_N/2 bins promediados.
 * @param  freq_bins     Array de SHM_N/2 floats con la frecuencia de
 *                       cada bin en Hz. Puede ser NULL.
 * @return Número de ventanas efectivamente promediadas (≥1), o 0 si error.
 */
uint32_t SHM_Welch(const float *señal_larga, uint32_t n_muestras,
                   FFT_Bin *espectro_out, float *freq_bins);

/**
 * @brief  Calcula la longitud mínima del buffer para SHM_Welch().
 * @return Número de muestras necesarias.
 */
uint32_t SHM_LongitudBufferWelch(void);

/**
 * @brief  Detecta picos modales en un espectro promediado.
 *
 *   Un bin es pico si su magnitud supera el umbral Y es mayor
 *   que sus dos vecinos inmediatos (máximo local).
 *
 * @param  espectro   Espectro de entrada (salida de SHM_Welch).
 * @param  N_2        Número de bins = SHM_N / 2.
 * @param  fs_hz      Frecuencia de muestreo.
 * @param  umbral     Magnitud mínima para considerar un pico.
 * @param  picos_out  Array de salida con los picos encontrados.
 * @param  n_picos    Número de picos encontrados (salida).
 */
void SHM_DetectarPicos(const FFT_Bin *espectro, uint32_t N_2,
                       float fs_hz, float umbral,
                       SHM_Pico *picos_out, uint32_t *n_picos);

/**
 * @brief  Fija el umbral efectivo de detección de picos.
 *
 *   SHM_Procesar() usa shm_umbral_pico en lugar de la macro, así que el
 *   cambio se aplica en el siguiente ciclo sin recompilar ni reiniciar.
 *
 * @param  g  Umbral en g; se satura a [SHM_UMBRAL_MIN, SHM_UMBRAL_MAX].
 * @return    Umbral realmente aplicado.
 */
float SHM_SetUmbral(float g);

/**
 * @brief  Graba la línea base (estado sano del edificio).
 *
 *   Debe llamarse una vez cuando el edificio está en buen estado.
 *   Guarda los picos modales actuales como referencia.
 *
 * @param  lb       Puntero a la estructura de línea base a llenar.
 * @param  picos    Picos detectados en la medición actual.
 * @param  n_picos  Número de picos.
 */
void SHM_GrabarLineaBase(SHM_LineaBase *lb,
                         const SHM_Pico *picos, uint32_t n_picos);

/**
 * @brief  Calcula el Damage Index comparando medición vs línea base.
 *
 *   Para cada pico modal de la línea base, busca el pico más
 *   cercano en la medición actual y calcula el desplazamiento
 *   relativo de frecuencia: DI = |f_actual - f_ref| / f_ref.
 *   Retorna el DI máximo entre todos los modos.
 *
 * @param  lb       Línea base de referencia.
 * @param  picos    Picos de la medición actual.
 * @param  n_picos  Número de picos actuales.
 * @return DI en el rango [0, 1]. 0 = sin cambio. >0.05 = alerta.
 */
float SHM_CalcularDamageIndex(const SHM_LineaBase *lb,
                              const SHM_Pico *picos, uint32_t n_picos);

/**
 * @brief  Pipeline completo de SHM en una sola llamada.
 *
 *   Ejecuta en orden: Welch → DetectarPicos → DamageIndex → Estado.
 *
 * @param  señal_larga  Buffer de muestras (ver SHM_LongitudBufferWelch()).
 * @param  n_muestras   Longitud del buffer.
 * @param  lb           Línea base de referencia (puede ser NULL si aún
 *                      no se grabó; en ese caso DI = 0).
 * @param  resultado    Estructura de salida con el diagnóstico completo.
 * @return 0 si OK, -1 si error.
 */
int SHM_Procesar(float *señal_larga, uint32_t n_muestras,
                 const SHM_LineaBase *lb, SHM_Resultado *resultado);

/* Buffer público del espectro Welch — disponible después de SHM_Procesar() */
extern FFT_Bin shm_espectro_publico[SHM_N / 2];

#endif /* INC_SHM_H_ */
