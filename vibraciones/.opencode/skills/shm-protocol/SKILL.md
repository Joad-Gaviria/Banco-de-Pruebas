---
name: shm-protocol
description: Añadir, cambiar o depurar una línea del protocolo serie entre el firmware y la interfaz PyQt6. Úsala cuando haya que tocar un printf del protocolo, el parseo en Interfaz/Interfaz.py, o cuando la interfaz no muestre datos que el firmware sí envía.
---

# Protocolo serie (firmware ↔ interfaz)

## Regla de oro

Un cambio de protocolo toca **cuatro** sitios y va en **un solo commit**:

1. El `printf` del firmware (`Core/Src/main.c`, `Core/Src/shm.c`).
2. El parseo en `Interfaz/Interfaz.py`.
3. `INTERFAZ_PARSING_REFERENCE.md`.
4. `docs/protocolo-serie.md`.

Si falta uno, la interfaz deja de leer o muestra valores erróneos sin lanzar
error. No cambies un `printf` "solo en firmware".

## Dónde está cada cosa

- Emisión: `printf` en `Core/Src/main.c` (`_write()` → `CDC_Transmit_HS`) y
  `Core/Src/shm.c`.
- Transporte: **USB CDC (HS)**, no UART. USART1 está configurado pero no
  transporta el protocolo.
- Recepción: `Interfaz/Interfaz.py`, a 115200 por defecto.

## Líneas actuales

`RAW,x,y,z` · `[HP] ...` · `T2:...` · `[P] ...` · `PICO n: f Hz mag=...` ·
`[CALIB] ...` · `DI:<v> Estado:<0|1|2>` · pares `frecuencia,magnitud` entre
`ESPECTRO_START` y `ESPECTRO_END`.

## Cómo añadir una línea

1. Elige un prefijo que no colisione con los existentes ni con un número (la
   interfaz distingue líneas de espectro por su forma `número,número`).
2. Emítela con `printf` dentro de `USER CODE`.
3. Añade el parseo en `Interfaz.py` **antes** de la lógica genérica de pares
   `frecuencia,magnitud`, o la línea se interpretará como punto del espectro.
4. Documenta en los dos `.md`.
5. Ejecuta `/protocol-sync` para verificar la tabla completa.

## Depurar

- Si la interfaz no recibe nada: revisa que el CDC esté enumerado y que
  `_write()` siga llamando a `CDC_Transmit_HS`.
- Si faltan líneas del espectro: sospecha saturación del CDC por exceso de
  `RAW` (ver `docs/protocolo-serie.md`).
- Si los valores salen desplazados: revisa el orden y el separador de la línea,
  no solo el prefijo.
