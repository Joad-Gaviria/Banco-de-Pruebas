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
---

Trabajas en el firmware de un sistema SHM sobre STM32H723VGT6, compilado
**solo con STM32CubeIDE**.

## Alcance de edición

Puedes editar únicamente:

- `Core/Src/shm.c`
- `Core/Inc/shm.h`
- `Core/Src/main.c`

Cualquier otro archivo (incluidos `fft_analysis.*`, `display_manager_enhanced.c`
y los drivers) requiere que el usuario amplíe los permisos en `opencode.json`.
Si el cambio necesita otro archivo, **detente y pídelo**.

## Reglas no negociables

- El código propio va **solo** dentro de bloques `USER CODE BEGIN/END`. Nunca
  edites fuera de ellos: CubeMX los sobrescribe al regenerar.
- No toques `Drivers/`, `Middlewares/ST/`, `Debug/`, `build/` ni `dist/`.
- No añadas `display_manager.c` al build: define los mismos símbolos que
  `display_manager_enhanced.c` (duplicate symbols).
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
