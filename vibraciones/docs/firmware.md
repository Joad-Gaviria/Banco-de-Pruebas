# Firmware (STM32H723VGT6)

Reglas de compilación, generación de código y periféricos.

## Compilación

- Toolchain: **GNU Tools for STM32 14.3.rel1**, la que trae **STM32CubeIDE
  1.16.1**.
- `arm-none-eabi-gcc` y `make` **no están en el PATH**: el build se hace con el
  IDE o con su CLI headless, nunca invocando `gcc`/`make` a mano.
- `Debug/` es generado y **no debe editarse a mano**.
- `build/` y `dist/` corresponden al empaquetado de la interfaz de escritorio,
  no al firmware.

### Build principal: script headless

1. Una sola vez, y de nuevo si cambia la instalación de CubeIDE, genera las
   rutas locales (**no versionadas**):

   ```powershell
   powershell -ExecutionPolicy Bypass -File tools/descubrir-toolchain.ps1 -OutFile tools/toolchain.local.ps1
   ```

   `tools/descubrir-toolchain.ps1` es de **solo lectura** salvo con `-OutFile`,
   que escribe `tools/toolchain.local.ps1` (ignorado por Git).

2. Compila:

   ```powershell
   powershell -NoProfile -ExecutionPolicy Bypass -File tools/build-headless.ps1
   ```

   Usa `stm32cubeidec.exe` con un workspace temporal (`%TEMP%\cubeide-ws`) y
   `-import <repo> -cleanBuild Sismografo/Debug`. Deja `Debug/Sismografo.elf` y
   un log **UTF-8** en `%TEMP%\cubeide-ws\build-<fecha>.log`.

   - `-DryRun` muestra el comando sin compilar.
   - Aborta si detecta `stm32cubeide.exe` en ejecución (dos procesos sobre el
     mismo proyecto pueden corromper `Debug/`); `-Force` lo omite y es riesgoso.
   - Las rutas se leen de `tools/toolchain.local.ps1` o de
     `$env:CUBEIDE_HEADLESS`; nunca se versionan rutas absolutas.

### Alternativa: build desde el IDE

`Project → Build All` en STM32CubeIDE. Equivale al script, pero no deja log
grepable ni comprueba que el IDE esté cerrado.

### Opcional y riesgoso: `make` directo sobre `Debug/`

Los `makefile` y `subdir.mk` de `Debug/` son **generados** y pueden estar
desactualizados respecto a `.cproject` (por ejemplo, tras cambiar exclusiones
de archivos). Invocar `make` sobre ellos reproduce una foto vieja de la
configuración y puede compilar archivos que ya están excluidos. Solo como
diagnóstico, nunca como build de referencia.

## Generación de código

- `Sismografo.ioc` es la configuración de CubeMX. Al regenerar, el código propio
  debe permanecer dentro de los bloques `USER CODE BEGIN/END`.
- `Drivers/` y `Middlewares/ST/` son generados: no modificarlos ni revisarlos
  salvo necesidad real.

## Trampa: `display_manager` duplicado

- **Solo `display_manager_enhanced.c` se compila.** El build gestionado incluye
  todos los `.c` de `Core/Src`, así que la exclusión es **explícita**:
  `.cproject` → configuración **Debug** → entrada `Core` con
  `excluding="Src/display_manager.c"` (equivalente a *clic derecho →
  Resource Configurations → Exclude from Build*).
- `display_manager.c` define los mismos símbolos (`DisplayManager_Init`,
  `UpdateSensorData`, `ShowMessage`, `Clear`, `ShowCalibration`,
  `ShowSHMResult`); si se quita la exclusión, el enlace falla con *multiple
  definition* y `collect2: error: ld returned 1 exit status`.
- La exclusión está **solo en la configuración Debug**. Release no la tiene y
  fallaría igual si se compila.
- Si tras regenerar `.cproject` la exclusión desaparece, hay que volver a
  añadirla: no es una suposición, es configuración del IDE.
- `st7735_text.c` y `st7735_text_enhanced.c` **sí** se compilan ambos.

## Sensores

- Sensor principal: **MPU6050 en I2C2**.
- Fallback: **LIS3DSH en I2C1**, seleccionado por la variable `sensor_activo`.
- La documentación que dice únicamente "LIS3DH" está desactualizada: el chip de
  respaldo es LIS3DSH y convive con el MPU6050.

## Pantalla y USB

- Pantalla **ST7735 por SPI4** (TX-only), alimentada con **TIM1 CH2N**.
- **USB OTG HS en modo Device FS** (`PA11`/`PA12`), que es el canal del
  protocolo serie (ver [protocolo-serie](protocolo-serie.md)).

## Archivos propios relevantes

| Archivo | Rol |
| --- | --- |
| `Core/Src/main.c` | Inicialización, `_write()`, calibración (`CALIB_*`) |
| `Core/Src/shm.c`, `Core/Inc/shm.h` | Pipeline SHM, Welch, detección de picos |
| `Core/Src/fft_analysis.c`, `Core/Inc/fft_analysis.h` | FFT Cooley-Tukey radix-2 |
| `Core/Src/display_manager_enhanced.c` | Interfaz de la pantalla (el único que se compila; `display_manager.c` está excluido en `.cproject`) |
| `Core/Src/mpu6050_driver.c`, `Core/Src/lis3dh_driver.c` | Drivers de sensores |
