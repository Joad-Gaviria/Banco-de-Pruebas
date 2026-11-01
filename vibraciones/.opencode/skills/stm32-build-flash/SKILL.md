---
name: stm32-build-flash
description: Compilar y flashear el firmware del STM32H723 con STM32CubeIDE. Úsala cuando haya que generar el .elf/bin, resolver errores de build, o grabar el microcontrolador con ST-LINK. No sirve para empaquetar la interfaz de escritorio (para eso está release-exe).
---

# Compilar y flashear el firmware

## Antes de empezar

- El build **solo** se hace con **STM32CubeIDE** y la toolchain **GNU Tools for
  STM32 14.3.rel1**.
- `arm-none-eabi-gcc` y `make` **no están en el PATH** en esta máquina. No
  intentes compilar por línea de comandos: fallará.
- `Debug/` es generado. No lo edites ni lo commitees (está en `.gitignore`).

## Compilar

1. Abre `Sismografo.ioc` / el proyecto en STM32CubeIDE.
2. `Project → Build All` (o el botón de build de la perspectiva C/C++).
3. Revisa la consola: el binario sale en `Debug/`.

**TODO(usuario):** documentar la ruta exacta de la toolchain instalada y, si
existe, el comando *headless* de CubeIDE para compilar desde terminal. No se
inventa aquí.

## Flashear

1. Conecta la placa por ST-LINK (o el depurador que uses).
2. `Run → Debug` o `Run` en CubeIDE para grabar y arrancar.

**TODO(usuario):** confirmar el modelo de depurador y si se usa STM32CubeProgrammer.

## Errores típicos

| Síntoma | Causa probable |
| --- | --- |
| *duplicate symbols* en `display_manager_*` | Se añadió `display_manager.c` al build; solo debe compilarse `display_manager_enhanced.c` |
| El cambio desaparece tras regenerar | Se editó fuera de los bloques `USER CODE BEGIN/END` |
| Faltan símbolos del HAL | Se tocó `Drivers/` o `Middlewares/ST/`, que son generados |

## Después de compilar

- Si el cambio toca el protocolo serie, verifica la skill `shm-protocol`.
- Si cambian constantes del pipeline, actualiza `docs/dsp-pipeline.md`.
