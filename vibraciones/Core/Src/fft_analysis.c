/*
 * fft_analysis.c
 *
 *  Created on: 27/03/2026
 *      Author: joadj
 *
 *  Envoltorio de la FFT real sobre CMSIS-DSP (arm_rfft_fast_f32).
 *  Sustituye la implementación propia Cooley-Tukey radix-2: ARM usa
 *  CFFT radix-4/8 con tablas de twiddles en flash y la FPU del M7.
 *
 *  La API pública (FFT_Calcular / FFT_FrecuenciaDominante / FFT_Normalizar)
 *  no cambia, así que shm.c y main.c siguen igual.
 */

#include "fft_analysis.h"
#include "arm_math.h"

/* ── Helpers internos ──────────────────────────────────── */

/**
 * Verifica si n es potencia de 2.
 * Truco: n & (n-1) == 0 solo cuando n es potencia de 2.
 */
static int es_potencia_de_2(uint32_t n)
{
    return (n >= 2) && ((n & (n - 1)) == 0);
}

/* ── Estado interno de la RFFT ─────────────────────────── */

/*
 * Instancia de ARM inicializada una sola vez por tamaño: se reinicializa
 * únicamente si el llamador cambia N (el firmware siempre usa SHM_N = 512,
 * pero la API documenta 64..2048).
 *
 * No es reentrante, igual que antes; en un micro sin RTOS es seguro.
 */
static arm_rfft_fast_instance_f32 _inst;
static uint32_t                    _inst_n = 0;

/*
 * Salida intercalada de la RFFT: N floats.
 *   _out[0]           = DC           (k = 0)
 *   _out[1]           = Nyquist      (k = N/2, se descarta)
 *   _out[2k], [2k+1]  = re, im del bin k
 */
static float _out[FFT_MAX_SIZE];

/* ── Implementación de la API pública ──────────────────── */

int FFT_Calcular(float *entrada, FFT_Bin *salida, uint32_t N,
                 float fs_hz, float *freq_bins)
{
    /* Envoltorio histórico: magnitud + fase (comportamiento original) */
    return FFT_CalcularEspectro(entrada, salida, N, fs_hz, freq_bins, 1);
}

int FFT_CalcularEspectro(float *entrada, FFT_Bin *salida, uint32_t N,
                         float fs_hz, float *freq_bins, int calcular_fase)
{
    /* Validación de entrada */
    if (!es_potencia_de_2(N) || N > FFT_MAX_SIZE ||
        entrada == NULL || salida == NULL) {
        return -1;
    }

    /* ── Inicializar la RFFT si cambió el tamaño ── */
    if (_inst_n != N) {
        if (arm_rfft_fast_init_f32(&_inst, N) != ARM_MATH_SUCCESS) {
            return -1;
        }
        _inst_n = N;
    }

    /* ── Ejecutar la RFFT de ARM ──
     *
     * IMPORTANTE: arm_rfft_fast_f32() hace la CFFT in-place sobre 'entrada'
     * (bit-reversal incluido), por eso el buffer de entrada se modifica.
     * No normaliza: la escala 1/(N/2) sigue aplicándose en SHM_Welch().
     */
    arm_rfft_fast_f32(&_inst, entrada, _out, 0);

    /* ── Bin 0 (DC): valor real; su fase no es significativa ── */
    salida[0].magnitud = fabsf(_out[0]);
    salida[0].fase     = 0.0f;
    if (freq_bins != NULL) {
        freq_bins[0] = 0.0f;
    }

    /* ── Bins 1 .. N/2-1: frecuencias positivas ──
     *
     * El espejo (N/2 .. N-1) no aporta información nueva para señal real y
     * el bin de Nyquist se descarta, igual que en la implementación anterior.
     * Frecuencia de cada bin k: f_k = k * fs / N
     */
    for (uint32_t k = 1; k < N / 2; k++) {
        float re = _out[2 * k];
        float im = _out[2 * k + 1];

        arm_sqrt_f32(re * re + im * im, &salida[k].magnitud);

        if (calcular_fase) {
            arm_atan2_f32(im, re, &salida[k].fase);   /* radianes en [-π, π] */
        } else {
            /* Welch solo usa la fase de una ventana: ahorra un atan2 por bin */
            salida[k].fase = 0.0f;
        }

        if (freq_bins != NULL) {
            freq_bins[k] = (float)k * fs_hz / (float)N;
        }
    }

    return 0;
}

float FFT_FrecuenciaDominante(const FFT_Bin *salida, uint32_t N_2, float fs_hz)
{
    uint32_t idx_max = 0;
    float    mag_max = salida[0].magnitud;

    /*
     * Ignoramos el bin 0 (DC) porque suele ser el mayor
     * y no representa una frecuencia de vibración real.
     * Empezamos desde k = 1.
     */
    for (uint32_t k = 1; k < N_2; k++) {
        if (salida[k].magnitud > mag_max) {
            mag_max = salida[k].magnitud;
            idx_max = k;
        }
    }

    /* f = k * fs / N = k * fs / (2 * N_2) */
    return (float)idx_max * fs_hz / (float)(2 * N_2);
}

void FFT_Normalizar(FFT_Bin *salida, uint32_t N_2)
{
    /*
     * La FFT sin normalizar acumula la energía de N muestras.
     * Dividir por N/2 escala la magnitud al rango de la señal original.
     * El factor 2 compensa el espejo descartado (bins N/2..N-1).
     *
     * No se usa arm_scale_f32() porque FFT_Bin intercala magnitud y fase.
     */
    float escala = 1.0f / (float)N_2;
    for (uint32_t k = 0; k < N_2; k++) {
        salida[k].magnitud *= escala;
    }
}
