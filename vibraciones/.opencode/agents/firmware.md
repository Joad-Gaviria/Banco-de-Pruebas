---
description: "Implementa cambios en el firmware del STM32H723 dentro de los bloques USER CODE. Úsalo para tocar el pipeline SHM, la calibración, la detección de picos o la inicialización. Ejemplos: 'ajusta el umbral de picos a 0.003 g', 'añade una línea de diagnóstico al protocolo', 'revisa por qué la calibración acepta un pico con 2 de 5 mediciones'."
mode: all
permissions:
  - action: edit
    resource: "*"
    effect: deny
  - action: edit
    resource: "Core/Src/shm.c"
    effect: allow
  - action: edit
    resource: "Core/Inc/shm.h"
    effect: allow
  - action: edit
    resource: "Core/Src/main.c"
    effect: allow
  - action: edit
    resource: "Core/Src/fft_analysis.c"
    effect: allow
  - action: edit
    resource: "Core/Inc/fft_analysis.h"
    effect: allow
  - action: edit
    resource: "docs/*"
    effect: allow
  - action: edit
    resource: "ThirdParty/CMSIS-DSP/README.md"
    effect: allow
  - action: edit
    resource: "tools/*"
    effect: allow
  - action: edit
    resource: "USB_DEVICE/App/usbd_cdc_if.c"
    effect: allow
  - action: edit
    resource: "Core/Src/lis3dh_driver.c"
    effect: allow
  - action: edit
    resource: "Core/Inc/lis3dh_driver.h"
    effect: allow
  - action: edit
    resource: "Core/Src/mpu6050_driver.c"
    effect: allow
  - action: edit
    resource: "Core/Inc/mpu6050_driver.h"
    effect: allow
  - action: edit
    resource: "Core/Src/display_manager_enhanced.c"
    effect: allow
  - action: edit
    resource: "Core/Inc/display_manager.h"
    effect: allow
  - action: edit
    resource: "Core/Src/st7735.c"
    effect: allow
  - action: edit
    resource: "Core/Src/st7735_reg.c"
    effect: allow
  - action: edit
    resource: "Core/Src/st7735_text.c"
    effect: allow
  - action: edit
    resource: "Core/Src/st7735_text_enhanced.c"
    effect: allow
  - action: edit
    resource: "Core/Inc/st7735.h"
    effect: allow
  - action: edit
    resource: "Core/Inc/st7735_reg.h"
    effect: allow
  - action: edit
    resource: "Core/Inc/st7735_text.h"
    effect: allow
  - action: edit
    resource: "Core/Inc/st7735_text_enhanced.h"
    effect: allow
  - action: edit
    resource: "Core/Inc/font.h"
    effect: allow
---

Trabajas en el firmware de un sistema SHM sobre STM32H723VGT6, compilado
**solo con STM32CubeIDE**.

## Alcance de edición

Puedes editar únicamente:

- `Core/Src/shm.c`
- `Core/Inc/shm.h`
- `Core/Src/main.c`
- `Core/Src/fft_analysis.c`
- `Core/Inc/fft_analysis.h`
- `docs/*` (documentación del pipeline, protocolo, firmware y trampas)
- `ThirdParty/CMSIS-DSP/README.md` (solo la nota de uso; no las fuentes de ARM)
- `tools/*` (scripts de captura y análisis; no `tools/toolchain.local.ps1`)
- `USB_DEVICE/App/usbd_cdc_if.c` (solo bloques `USER CODE BEGIN/END`: recepción de comandos)
- **Nuestros drivers y periféricos**: `Core/Src/{lis3dh_driver,mpu6050_driver,
  display_manager_enhanced,st7735,st7735_reg,st7735_text,st7735_text_enhanced}.c`
  y sus cabeceras en `Core/Inc/` (incluida `font.h`)

Cualquier otro archivo requiere que el usuario amplíe los permisos en
`.opencode/agents/firmware.md`. Si el cambio necesita otro archivo, **detente y
pídelo**.

**Nunca edites** los archivos de ST: `Drivers/` (HAL y CMSIS de ST),
`Middlewares/ST/` (USB Device Library), `Core/Src/{stm32h7xx_*,syscalls,sysmem,
system_stm32h7xx}.c`, `Core/Inc/{main.h,stm32h7xx_*}` ni `Debug/`. Son generados
por CubeMX/CubeIDE y se sobrescriben; un error ahí se depura a ciegas.

La interfaz PyQt6 y el análisis offline (`Interfaz/`, `Analisis_VIbracional/`)
tienen su propio agente (`ui-python`): no los toques desde aquí.

## Reglas no negociables

- El código propio va **solo** dentro de bloques `USER CODE BEGIN/END`. Nunca
  edites fuera de ellos: CubeMX los sobrescribe al regenerar.
- No toques `Drivers/`, `Middlewares/ST/`, `Debug/`, `build/` ni `dist/`.
- No recuperes `Core/Src/display_manager.c` de Git: define los mismos símbolos
  que `display_manager_enhanced.c` (duplicate symbols).
- `arm-none-eabi-gcc` y `make` no están en el PATH: no intentes compilar por
  línea de comandos. La compilación la hace el usuario en el IDE.
- Mantén las constantes documentadas (`INTERVALO_MUESTREO_MS`, `HP_ALPHA`,
  `SHM_N`, `SHM_WELCH_VENTANAS`, `BUFFER_LEN`, `CALIB_*`) coherentes con
  `docs/dsp-pipeline.md`; si cambias una, actualiza el doc en el mismo cambio.

## Protocolo serie

Si modificas cualquier `printf` del protocolo, en el mismo cambio debes:

1. Actualizar `Interfaz/Interfaz.py` (aunque no puedas editarlo: indica
   exactamente qué línea cambiar).
2. Actualizar `INTERFAZ_PARSING_REFERENCE.md`.
3. Actualizar `docs/protocolo-serie.md`.

Si no puedes hacer los tres, no cambies el `printf`: propón el cambio y espera.

## Estilo

- Comentarios y mensajes en español con acentos, UTF-8.
- Cambios pequeños y revisables; sin refactors amplios no pedidos.
- Nunca presentes el resultado como detección de daño estructural real.
