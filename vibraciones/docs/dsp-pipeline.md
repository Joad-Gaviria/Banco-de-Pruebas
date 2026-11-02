# Pipeline DSP del firmware

Detalle del procesamiento de vibración que corre en el STM32H723VGT6. Los
nombres de constantes son los del código (`Core/Inc/shm.h`, `Core/Src/main.c`).

## 1. Muestreo

- Frecuencia nominal **100 Hz**: `INTERVALO_MUESTREO_MS = 10`.
- La rejilla avanza de 10 en 10 ms (`tick_ultimo += INTERVALO_MUESTREO_MS`)
  para que el jitter del lazo no desplace las muestras. Solo si el retraso
  supera 5 intervalos se resincroniza contra `HAL_GetTick()`.
- Se procesa una magnitud escalar `sqrt(x² + y² + z²)`, no los tres ejes por
  separado.

### fs real: no siempre son 100 Hz

El refresco de la pantalla ST7735 (`DISPLAY_UPDATE_INTERVAL_MS = 500` en
`display_manager_enhanced.c`) se ejecuta dentro del bloque de muestreo y bloquea
el lazo **~100 ms**. Con la pantalla activa eso da una fs real de
`(10×50 + 100)/51 ≈ 11.8 ms` → **~84 Hz**, es decir, todas las frecuencias del
espectro salen ~18 % altas respecto a `SHM_FS_HZ = 100`.

Medición de referencia con pantalla activa: 1280 muestras en 15.20 s (84.2 Hz);
con `CMD:RAW 1`, 1015 líneas en 12.0 s (84.6 Hz).

- Para medir, desactivar la pantalla: `CMD:PANTALLA 0` (o
  `tools/medir.py --pantalla off`). Con ella apagada la fs real vuelve a 100 Hz.
- Comprobar la fs real en cada captura: `tools/analizar_captura.py` informa la
  tasa de líneas `RAW` y `tools/capturar_serie.py --comando "CMD:RAW 1"`
  permite medirla a 1:1.
- El sensor no es el límite: el LIS3DSH se configura con `CTRL_REG4 = 0x7F`
  (ODR **400 Hz**, cuatro veces la fs del lazo) y `CTRL_REG5 = 0x00` (±2 g,
  BW 800 Hz), así que cada sondeo a 10 ms recibe una muestra nueva sin cambiar
  la respuesta en 0–20 Hz. Con ODR = 100 Hz (valor anterior, `0x6F`) el ODR del
  sensor y el periodo de sondeo coincidían y de vez en cuando se leía dos veces
  la misma muestra.
- Trampa del otro sensor: el driver del MPU6050 usaba `SMPLRT_DIV = 99` con
  `CONFIG = 0x01` (DLPF activo), lo que daba **10 Hz** de ODR, no 100 Hz
  (`1 kHz / (1 + 99)`; los 10 kHz solo aplican con el DLPF desactivado). Ya está
  corregido a `SMPLRT_DIV = 4` → 200 Hz; ver
  [trampas-y-estado](trampas-y-estado.md).

## 2. Filtro pasa-altos

- Pasa-altos de primer orden con `HP_ALPHA = 0.9950` (frecuencia de corte
  aproximada 0.5 Hz).
- Inicialización **sin transitorio** y *warm-up* de 1000 muestras antes de
  considerar válida la señal.

## 3. Ventana y FFT

- Ventana **Hanning** generada una vez con `arm_hanning_f32()` (CMSIS-DSP)
  y aplicada con `arm_mult_f32()`. Usa la definición canónica `2πn/N`; la
  versión anterior usaba `2πn/(N−1)`, una diferencia <0.1 % en la forma.
- **FFT real de CMSIS-DSP** (`arm_rfft_fast_f32`) de `SHM_N = 512` muestras →
  resolución de 0.195 Hz/bin.
- `Core/Src/fft_analysis.c` es un envoltorio: conserva la API `FFT_Calcular()`
  y devuelve `FFT_Bin` (magnitud + fase). El algoritmo propio Cooley-Tukey
  radix-2 ya no existe en el proyecto.
- `arm_rfft_fast_f32()` no normaliza. La escala `1/(SHM_N/2)` se aplica en
  `SHM_Welch()`, así que los espectros siguen en la misma escala servida por
  el protocolo.

## 4. Promediado Welch

- `SHM_WELCH_VENTANAS = 4` ventanas con 50 % de solapamiento.
- `BUFFER_LEN = 1280` muestras, es decir ~12.8 s de señal por espectro.

> **Advertencia:** la documentación que dice 8 ventanas, 2304 muestras o 23 s
> está desactualizada. El valor vigente es 4 ventanas / 1280 muestras / ~12.8 s.

## 5. Detección de picos (`shm.h`)

| Parámetro | Valor |
| --- | --- |
| Umbral de magnitud | `0.002 g` por defecto (`shm_umbral_pico`, cambiable con `CMD:UMBRAL`) |
| Frecuencia máxima analizada | 20 Hz |
| Suavizado | 3 bins |
| Radio local | 2 |
| Radio SNR | 12 |
| Factor SNR | 1.8 |
| Prominencia mínima | 10 % del máximo |
| Distancia mínima entre picos | 4 bins |

### Umbral efectivo y calibración en reposo

`SHM_UMBRAL_PICO` en `shm.h` es solo el **valor de arranque**: el detector usa
la variable `shm_umbral_pico`, que `CMD:UMBRAL <g>` cambia sin recompilar
(`SHM_SetUmbral()` la satura a `1e-6…0.1 g`; `CMD:UMBRAL DEF` la devuelve al
valor de fábrica).

Motivo: en reposo el máximo del espectro medido es `2.1e-4 … 9.1e-4 g`, es
decir 5–10 veces por debajo de los 0.002 g de fábrica. Con ese umbral la
calibración nunca encuentra picos y se queda reintentando
(`[CALIB] Sin picos detectados`), así que no hay línea base ni DI. Para calibrar
sin excitar la estructura hay que bajarlo (p. ej. `0.0002`).

Un bin se acepta como pico solo si cumple **las tres** condiciones a la vez:
magnitud `> umbral`, `SNR local > 1.8` y magnitud `> 10 % del máximo`. Bajar el
umbral por debajo del ruido hace que se acepten bins de ruido; si eso pasa,
revisar también `SHM_SNR_LOCAL_FACTOR` y `SHM_PEAK_PROMINENCE_MIN`.

## 6. Línea base (calibración)

- Se toman **5 mediciones**.
- Un pico se acepta como referencia si aparece en **≥ 3** mediciones con
  tolerancia de **±0.4 Hz**.
- Constantes `CALIB_*` en `Core/Src/main.c`.

## 7. Damage Index (DI del firmware)

```
DI = |f_actual − f_ref| / f_ref      (peor modo)
```

La **magnitud no entra** en el DI: solo el desplazamiento de frecuencia. Un
cambio de amplitud por otra excitación no debe parecer daño estructural.

| DI | Estado |
| --- | --- |
| `< 2 %` | SANO (`Estado:0`) |
| `2 – 5 %` | VIGILAR (`Estado:1`) |
| `≥ 5 %` | ALERTA (`Estado:2`) |

El DI compara la frecuencia del modo actual contra la línea base. Sirve para
**detectar cambios en la respuesta vibracional**, no para diagnosticar daño.

## 8. DI del análisis offline: no confundirlos

`Analisis_VIbracional/Analisis_VIbracional.py` calcula un **DI modificado**:

```
DI modificado = energía × nº de picos / 100
```

Es una métrica distinta, con otra escala y otro significado, que **no** es
comparable con el DI del firmware ni con sus umbrales. No mezclarlos en
informes, gráficas ni conclusiones.

## 9. Normalización del espectro

El `shm.c` de la rama activa normaliza la magnitud por `1/(N/2)`. Existe una
variante posterior (respaldada en el ZIP descrito en
[trampas-y-estado](trampas-y-estado.md)) que **omite** esa normalización y por
tanto produce magnitudes mayores. Si comparas espectros entre copias, verifica
cuál normalización se está usando.
