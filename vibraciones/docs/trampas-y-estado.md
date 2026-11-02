# Trampas y estado del proyecto

Cosas que se rompen, se confunden o están desactualizadas. Léelo antes de
editar.

## Copias del proyecto

| Ruta | Estado |
| --- | --- |
| `Sismografo_VSCODE/` | **Fuente de verdad activa**: firmware + interfaz PyQt6 + análisis. Es un repositorio Git (rama `main`), por lo que ahora **sí hay rollback**: commitear antes de cambios grandes. |
| `SHM_Patrimonio/` | Snapshot publicado en GitHub (`Joad-Gaviria/SHM_Patrimonio`, rama `Joad`). Firmware antiguo y UI **Tkinter** (`Lector.py`). **No asumir que refleja el código actual y no usarlo como remoto del proyecto activo.** |
| `SpectroCosmos/` | Clon Git vacío, sin commits. |

## Carpetas eliminadas y su respaldo

- `Sismografo/`, `Sismografo_pruebas/` y `Sismografo_pruebas_I2C/` fueron
  eliminados. Su respaldo está en:
  `%TEMP%\opencode\Sismografo_firmware_duplicados_20261031.zip`
- Ese ZIP contiene una **variante posterior** de:
  - `shm.c` **sin** la normalización `1/(N/2)` que reduce las magnitudes.
  - `main.c` con `RAW` limitado a 2 Hz y calibración por espectro promediado.
- No son la versión activa. Ver [dsp-pipeline](dsp-pipeline.md) para el efecto
  de la normalización.

## `.metadata/`

- Estado del workspace de STM32CubeIDE. **No editar.** Está fuera del repo, en
  el directorio padre.

## Documentación desactualizada

- Pipeline con **8 ventanas / 2304 muestras / 23 s**: incorrecto. El vigente es
  4 ventanas / 1280 muestras / ~12.8 s (ver [dsp-pipeline](dsp-pipeline.md)).
- Documentos que dicen solo **"LIS3DH"**: el sensor de respaldo es LIS3DSH
  (ver [firmware](firmware.md)).

## Trampas de la cadena de muestreo

- **La pantalla baja la fs real**: el refresco de la ST7735 bloquea el lazo
  ~100 ms cada 500 ms, lo que deja la fs real en ~84 Hz y estira las
  frecuencias ~18 %. Durante capturas: `CMD:PANTALLA 0`.
- **MPU6050 a 10 Hz (corregido)**: `CONFIG = 0x01` deja el DLPF activo y el
  reloj interno en 1 kHz, así que el antiguo `SMPLRT_DIV = 99` daba
  `1000/100 = 10 Hz`, no 100 Hz (el comentario original usaba 10 kHz, que solo
  vale con el DLPF desactivado). Ahora es `SMPLRT_DIV = 4` → 200 Hz. No volver
  a 99 con el DLPF activo: la señal tendría escalera de 10 Hz y el espectro no
  sería válido.
- **ODR del LIS3DSH > fs del lazo**: está en 400 Hz (`CTRL_REG4 = 0x7F`) a
  propósito; con ODR igual a la fs se repiten muestras por batido de relojes.

## Dos "Damage Index" distintos

- **DI del firmware**: `|f_actual − f_ref| / f_ref`, umbrales 2 % / 5 %.
- **DI modificado del análisis offline**: `energía × nº picos / 100`.

Son métricas diferentes. No mezclarlas ni comparar sus valores
(ver [dsp-pipeline](dsp-pipeline.md#8-di-del-análisis-offline-no-confundirlos)).

## Aplicación de escritorio (PyQt6)

```powershell
cd Sismografo_VSCODE
pip install -r requirements.txt
python Interfaz/Interfaz.py
```

- `requirements.txt` cubre **solo la UI** (PyQt6, pyserial, matplotlib,
  PyInstaller). No incluye las dependencias del análisis offline.

## Empaquetado del ejecutable

- Empaquetar con `python build.py` → `dist/MONUMENTA_SPECTRA.exe`.
- `MONUMENTA_SPECTRA.spec` se eliminó del repositorio: tenía rutas absolutas de
  una máquina concreta. Empaquetar siempre con `build.py`.
- `build.py` incluye `Interfaz/Logo/`, **no** la carpeta `Logo/` de la raíz.
  **No eliminar `Interfaz/Logo`.**

## Análisis offline

```powershell
python Analisis_VIbracional/Analisis_VIbracional.py
```

- Lee `Sesion_Reposo.csv` y `Sesion_Golpeteo.csv` junto al script y escribe PNG
  en `outputs/`.
- Requiere `pandas`, `numpy`, `scipy` y `seaborn`, que **no** están en
  `requirements.txt`.
- `Analisis.txt` y `outputs/` son resultados de una corrida concreta;
  regenerarlos **no** es parte del build.

## Convenciones del repo

- **No hay tests, CI, lint ni formateador**: no inventar comandos de
  verificación.
- Código y comentarios en español con acentos; guardar en UTF-8.
- Windows con rutas que contienen espacios y OneDrive: citar siempre las rutas.
- No versionar ni duplicar `build/` y `dist/` (~1 GB de artefactos
  regenerables); ya están en `.gitignore`.
