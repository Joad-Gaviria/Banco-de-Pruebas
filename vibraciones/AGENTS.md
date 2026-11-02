# AGENTS.md

## Propósito y alcance

Sistema de **Structural Health Monitoring (SHM)** de bajo costo para estructuras patrimoniales de Popayán, Colombia. Captura aceleraciones triaxiales con un MEMS sobre **STM32H723VGT6**, estima el espectro de vibración promediado (Welch), detecta frecuencias modales y calcula un **Damage Index (DI)** contra una línea base.

El objetivo es **identificar cambios en la respuesta vibracional**, no diagnosticar daño estructural real. Las pruebas se hicieron en una estructura doméstica usada como banco de pruebas, **no en patrimonio real**. **No afirmar detección de daño ni validación en patrimonio.**

## Mapa de carpetas

| Ruta | Contenido |
| --- | --- |
| `Core/Src`, `Core/Inc` | Firmware propio: `shm.c/h`, `main.c`, `fft_analysis`, `display_manager*`, drivers `mpu6050`/`lis3dh`, `st7735*` |
| `USB_DEVICE/` | CDC HS, canal del protocolo serie |
| `Interfaz/` | Aplicación PyQt6 (`Interfaz.py`); `Interfaz/Logo/` lo usa el empaquetado |
| `Analisis_VIbracional/` | Análisis offline, CSV de sesiones y `outputs/` |
| `Sesiones/` | CSV de sesiones capturadas |
| `Markdown/` | Documentación temática previa y material histórico: `CREAR_EJECUTABLE.md`, `OPTIMIZACION_DETECCION_PICOS.md` (valores viejos, ver `docs/dsp-pipeline.md`), `Desarrollo.md` (prompt del paper) |
| `tools/` | Build headless (`build-headless.ps1`, `descubrir-toolchain.ps1`); `toolchain.local.ps1` es local e ignorado |
| `ThirdParty/CMSIS-DSP/` | Copia vendorizada de CMSIS-DSP 1.17.0 (solo las fuentes necesarias); ver su `README.md` |
| `Drivers/`, `Middlewares/`, `Debug/`, `build/`, `dist/` | Generados: no editar a mano |

**Fuente de verdad:** este directorio (`Sismografo_VSCODE/`, repo Git, rama `main`). `SHM_Patrimonio/` y `SpectroCosmos/` **no** lo son; ver `docs/trampas-y-estado.md`.

## Reglas de oro del firmware

- Compilar con **STM32CubeIDE 1.16.1** (GNU Tools for STM32 14.3.rel1) o con `tools/build-headless.ps1`. `arm-none-eabi-gcc` y `make` no están en el PATH y no se invocan a mano; `Debug/` es generado.
- El código propio vive únicamente dentro de bloques `USER CODE BEGIN/END`; `.ioc` es la configuración de CubeMX.
- `Drivers/` y `Middlewares/ST/` son generados: no modificarlos.
- Solo existe `display_manager_enhanced.c`. El antiguo `display_manager.c` se eliminó porque definía los mismos símbolos (duplicate symbols); no recuperarlo de Git sin excluirlo del build.
- Sensor principal MPU6050 en I2C2; fallback LIS3DSH en I2C1 (`sensor_activo`).

## Reglas de oro de la comunicación serie

- `printf` va por **USB CDC (HS)**, no por UART: `_write()` en `main.c` llama a `CDC_Transmit_HS`. USART1 está configurado pero no transporta el protocolo.
- Líneas del protocolo: `RAW,x,y,z`, `[HP]`, `T2:...`, `[P] ...`, `PICO n: f Hz mag=...`, `[CALIB] ...`, `DI:<v> Estado:<0|1|2>`, pares `frecuencia,magnitud` y `ESPECTRO_START/END`.
- **Si cambias cualquier `printf` del protocolo, actualiza en el mismo cambio `Interfaz/Interfaz.py` y `INTERFAZ_PARSING_REFERENCE.md`.**
- Enviar `RAW` a 100 Hz puede saturar el CDC y perder líneas del espectro.

## Documentación detallada

- `docs/dsp-pipeline.md` — muestreo, filtrado, Welch, picos, calibración y DI.
- `docs/protocolo-serie.md` — gramática de líneas, acoplamiento con la interfaz y CSV.
- `docs/firmware.md` — build, bloques USER CODE, sensores, pantalla y USB.
- `docs/trampas-y-estado.md` — copias del proyecto, docs desactualizados, empaquetado y DI offline.

## Convenciones

- No hay tests, CI, lint ni formateador: no inventar comandos de verificación.
- Código y comentarios en español con acentos; guardar en UTF-8.
- Windows con rutas que contienen espacios y OneDrive: citar siempre las rutas.
- No versionar `build/` ni `dist/` (~1 GB regenerable).
