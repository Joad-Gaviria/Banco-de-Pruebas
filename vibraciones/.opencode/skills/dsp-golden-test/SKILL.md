---
name: dsp-golden-test
description: "Crear o ejecutar una prueba dorada del pipeline DSP (frecuencia de pico y magnitud esperadas). Úsala cuando haya que verificar que un cambio en el filtrado, la FFT, Welch o la detección de picos no altera los resultados. Hoy no existe arnés, así que esta skill describe cómo construirlo."
---

# Prueba dorada del pipeline DSP

## Estado actual

**No existe arnés de pruebas.** No hay tests, CI, lint, espectro de referencia
ni script que ejecute el pipeline fuera del firmware. No inventes comandos.

## Qué habría que construir

1. **Señal de entrada determinista**: una o varias senoidales de frecuencia
   conocida (por ejemplo 2 Hz y 7 Hz) muestreadas a 100 Hz, con la misma
   longitud que espera el firmware (`BUFFER_LEN = 1280`).
2. **Ejecución del pipeline**: pasa-altos (`HP_ALPHA = 0.9950`), Hanning,
   FFT de `SHM_N = 512`, Welch de `SHM_WELCH_VENTANAS = 4` con 50 % de
   solapamiento.
3. **Salida congelada**: frecuencia del pico detectado y su magnitud, con
   tolerancia (por ejemplo ±0.2 Hz, que es ~1 bin de 0.195 Hz).
4. **Ubicación**: `tests/` en la raíz, o junto al análisis offline si se
   prefiere reutilizar Python.

## Decisión pendiente

El pipeline vive en C dentro del firmware; el análisis offline es Python. Hay
dos caminos y ninguno está decidido:

- **Portar el algoritmo a Python** y comparar contra el firmware.
- **Validar contra capturas reales** de `Sesiones/` con resultados ya
  conocidos.

**TODO(usuario):** elegir el camino y fijar las tolerancias aceptables.

## Reglas al implementarlo

- No dupliques el algoritmo en el firmware: la prueba debe ejercitar el mismo
  código o una copia explícitamente marcada como tal.
- La normalización importa: el `shm.c` activo normaliza por `1/(N/2)`; una
  variante respaldada en el ZIP no lo hace (ver `docs/dsp-pipeline.md`).
- Nada de esto valida detección de daño estructural: solo verifica que el
  procesamiento de señal es reproducible.
