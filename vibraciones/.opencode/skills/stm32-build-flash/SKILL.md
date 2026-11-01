---
name: stm32-build-flash
description: Compilar y flashear el firmware del STM32H723 con STM32CubeIDE. Úsala cuando haya que generar el .elf/bin, resolver errores de build, o grabar el microcontrolador con ST-LINK. No sirve para empaquetar la interfaz de escritorio (para eso está release-exe).
---

# Compilar y flashear el firmware

## Antes de empezar

- El build usa **STM32CubeIDE 1.16.1** y la toolchain **GNU Tools for STM32
  14.3.rel1** que trae dentro.
- `arm-none-eabi-gcc` y `make` **no están en el PATH** en esta máquina. No los
  invoques a mano: usa el IDE o la CLI headless.
- Las rutas de la instalación **no se versionan**: viven en
  `tools/toolchain.local.ps1` (ignorado por Git) o en `$env:CUBEIDE_HEADLESS`.
- `Debug/` es generado. No lo edites ni lo commitees (está en `.gitignore`).

## Compilar (build principal: script headless)

1. Si no existe `tools/toolchain.local.ps1` (o cambió la instalación), genéralo.
   El script es de **solo lectura** salvo con `-OutFile`:

   ```powershell
   powershell -ExecutionPolicy Bypass -File tools/descubrir-toolchain.ps1 -OutFile tools/toolchain.local.ps1
   ```

2. **Cierra STM32CubeIDE.** El script aborta si detecta `stm32cubeide.exe` en
   ejecución; `-Force` lo omite y es riesgoso (dos procesos sobre el mismo
   proyecto pueden corromper `Debug/`).

3. Compila:

   ```powershell
   powershell -NoProfile -ExecutionPolicy Bypass -File tools/build-headless.ps1
   ```

   Ejecuta `stm32cubeidec.exe` con un workspace temporal (`%TEMP%\cubeide-ws`) y
   `-import <repo> -cleanBuild Sismografo/Debug`. Genera `Debug/Sismografo.elf`
   y un log **UTF-8** en `%TEMP%\cubeide-ws\build-<fecha>.log`. `-DryRun` muestra
   el comando sin ejecutar nada.

4. Revisa el resultado sin abrir el log entero:

   ```powershell
   Select-String -Path "$env:TEMP\cubeide-ws\build-*.log" -Pattern 'error:|warning:|Build Finished'
   ```

**Alternativa:** `Project → Build All` en el IDE. Equivale al script, pero no
deja log grepable ni comprueba que el IDE esté cerrado.

**No ejecutes `make` directamente sobre `Debug/`.** Los `makefile` y
`subdir.mk` son generados y pueden estar desactualizados respecto a `.cproject`
(por ejemplo, con la exclusión de `display_manager.c`). Es opcional y riesgoso:
solo como diagnóstico, nunca como build de referencia.

## Flashear

1. Conecta la placa por ST-LINK (o el depurador que uses).
2. `Run → Debug` o `Run` en CubeIDE para grabar y arrancar.

**TODO(usuario):** confirmar el modelo de depurador y si se usa STM32CubeProgrammer.

## Errores típicos

| Síntoma | Causa probable |
| --- | --- |
| *multiple definition* de `DisplayManager_Init`, `UpdateSensorData`, `ShowMessage`, `Clear`, `ShowCalibration`, `ShowSHMResult` | Desapareció la exclusión de `display_manager.c` en `.cproject` (configuración Debug, entrada `Core`); solo debe compilarse `display_manager_enhanced.c` |
| El cambio desaparece tras regenerar | Se editó fuera de los bloques `USER CODE BEGIN/END` |
| Faltan símbolos del HAL | Se tocó `Drivers/` o `Middlewares/ST/`, que son generados |

## Después de compilar

- Si el cambio toca el protocolo serie, verifica la skill `shm-protocol`.
- Si cambian constantes del pipeline, actualiza `docs/dsp-pipeline.md`.
