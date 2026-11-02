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

## CMSIS-DSP vendorizado

- `ThirdParty/CMSIS-DSP/` es una copia **parcial** de CMSIS-DSP 1.17.0 (tag
  `v1.17.0`) con `Include/`, `PrivateInclude/` y solo los `.c` que usa el
  firmware. Detalle, procedencia y lista de archivos en su `README.md`.
- Se versiona a propósito: no se instala por el gestor de packs de CubeMX (que
  escribe en `Drivers/` y falla con `ProjectManager.LibraryCopy=1`).
- `.cproject` ya la declara en Debug y Release: include paths
  `../ThirdParty/CMSIS-DSP/Include` y `.../PrivateInclude`, y la carpeta
  `ThirdParty` como *source folder*.
- **No** se define `ARM_MATH_CM7`: desde CMSIS-DSP 1.10 el core se deduce de los
  macros del compilador.
- No se editan sus archivos a mano: para actualizar, se reemplaza la copia y se
  actualiza `VERSION.txt`.

## Generación de código

- `Sismografo.ioc` es la configuración de CubeMX. Al regenerar, el código propio
  debe permanecer dentro de los bloques `USER CODE BEGIN/END`.
- `Drivers/` y `Middlewares/ST/` son generados: no modificarlos ni revisarlos
  salvo necesidad real.
- Regenerar `.cproject` **borra** los include paths y la entrada `ThirdParty`.
  Reaplicarlos después.

## `display_manager` duplicado (resuelto)

- Solo existe `display_manager_enhanced.c`. El antiguo `display_manager.c` se
  eliminó del repositorio porque definía los mismos símbolos
  (`DisplayManager_Init`, `UpdateSensorData`, `ShowMessage`, `Clear`,
  `ShowCalibration`, `ShowSHMResult`) y rompía el enlace con *multiple
  definition*.
- Ya no hay exclusión en `.cproject`: no queda nada que excluir.
- Si alguien recupera el archivo de Git (`git show <commit>:Core/Src/display_manager.c`),
  debe volver a excluirlo del build o borrarlo otra vez.
- `st7735_text.c` y `st7735_text_enhanced.c` **sí** se compilan ambos.

## Sensores

- Sensor principal: **MPU6050 en I2C2**.
- Fallback: **LIS3DSH en I2C1**, seleccionado por la variable `sensor_activo`.
- El banner `[BOOT]` informa cuál quedó activo (`sensor=MPU6050|LIS3DSH|NINGUNO`)
  y se reimprime con `CMD:CALIB` (ver [protocolo-serie](protocolo-serie.md)).
- LIS3DSH: `CTRL_REG4 = 0x7F` → **ODR 400 Hz**, BDU y XYZ; `CTRL_REG5 = 0x00`
  → ±2 g, BW 800 Hz. El ODR va por encima de la fs del lazo (100 Hz) para que
  cada sondeo lea una muestra nueva.
- MPU6050: `CONFIG = 0x01` (DLPF 184 Hz → reloj interno de 1 kHz) y
  `SMPLRT_DIV = 4` → **ODR 200 Hz**, el doble de la fs del lazo. El divisor
  anterior (99) daba 10 Hz con el DLPF activo, no 100 Hz (ver
  [trampas-y-estado](trampas-y-estado.md)).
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
| `Core/Src/fft_analysis.c`, `Core/Inc/fft_analysis.h` | Envoltorio de la FFT real sobre CMSIS-DSP (`arm_rfft_fast_f32`) con la API `FFT_Calcular` |
| `Core/Src/display_manager_enhanced.c` | Interfaz de la pantalla (el antiguo `display_manager.c` se eliminó por duplicar símbolos) |
| `Core/Src/mpu6050_driver.c`, `Core/Src/lis3dh_driver.c` | Drivers de sensores |
