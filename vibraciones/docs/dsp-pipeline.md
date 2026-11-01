# Pipeline DSP del firmware

Detalle del procesamiento de vibración que corre en el STM32H723VGT6. Los
nombres de constantes son los del código (`Core/Inc/shm.h`, `Core/Src/main.c`).

## 1. Muestreo

- Frecuencia de **100 Hz**: `INTERVALO_MUESTREO_MS = 10`.
- Se procesa una magnitud escalar `sqrt(x² + y² + z²)`, no los tres ejes por
  separado.

## 2. Filtro pasa-altos

- Pasa-altos de primer orden con `HP_ALPHA = 0.9950` (frecuencia de corte
  aproximada 0.5 Hz).
- Inicialización **sin transitorio** y *warm-up* de 1000 muestras antes de
  considerar válida la señal.

## 3. Ventana y FFT

- Ventana **Hanning**.
- **FFT Cooley-Tukey radix-2** de `SHM_N = 512` muestras → resolución de
  0.195 Hz/bin.

## 4. Promediado Welch

- `SHM_WELCH_VENTANAS = 4` ventanas con 50 % de solapamiento.
- `BUFFER_LEN = 1280` muestras, es decir ~12.8 s de señal por espectro.

> **Advertencia:** la documentación que dice 8 ventanas, 2304 muestras o 23 s
> está desactualizada. El valor vigente es 4 ventanas / 1280 muestras / ~12.8 s.

## 5. Detección de picos (`shm.h`)

| Parámetro | Valor |
| --- | --- |
| Umbral de magnitud | `0.002 g` |
| Frecuencia máxima analizada | 20 Hz |
| Suavizado | 3 bins |
| Radio local | 2 |
| Radio SNR | 12 |
| Factor SNR | 1.8 |
| Prominencia mínima | 10 % del máximo |
| Distancia mínima entre picos | 4 bins |

## 6. Línea base (calibración)

- Se toman **5 mediciones**.
- Un pico se acepta como referencia si aparece en **≥ 3** mediciones con
  tolerancia de **±0.4 Hz**.
- Constantes `CALIB_*` en `Core/Src/main.c`.

## 7. Damage Index (DI del firmware)

```
DI = |f_actual − f_ref| / f_ref      (peor modo)
```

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
