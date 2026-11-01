# Firmware (STM32H723VGT6)

Reglas de compilación, generación de código y periféricos.

## Compilación

- Compilar **solo con STM32CubeIDE**, con la toolchain **GNU Tools for STM32
  14.3.rel1**.
- `arm-none-eabi-gcc` y `make` **no están en el PATH**: no hay build por línea
  de comandos disponible en esta máquina.
- `Debug/` es generado por el IDE y **no debe editarse a mano**.
- `build/` y `dist/` corresponden al empaquetado de la interfaz de escritorio,
  no al firmware.

## Generación de código

- `Sismografo.ioc` es la configuración de CubeMX. Al regenerar, el código propio
  debe permanecer dentro de los bloques `USER CODE BEGIN/END`.
- `Drivers/` y `Middlewares/ST/` son generados: no modificarlos ni revisarlos
  salvo necesidad real.

## Trampa: `display_manager` duplicado

- **Solo `display_manager_enhanced.c` se compila.**
- `display_manager.c` define los mismos símbolos; si se agrega al build se
  producen *duplicate symbols*.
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
| `Core/Src/display_manager_enhanced.c` | Interfaz de la pantalla (el único que se compila) |
| `Core/Src/mpu6050_driver.c`, `Core/Src/lis3dh_driver.c` | Drivers de sensores |
