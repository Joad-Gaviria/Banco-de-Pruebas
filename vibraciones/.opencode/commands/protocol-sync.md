---
description: Verifica que firmware, interfaz y documentación usan el mismo protocolo serie
agent: planner
---

Comprueba la sincronización del protocolo serie. Este comando es de **solo
lectura**: no modifiques archivos, solo reporta.

Pasos:

1. Enumera todos los `printf` que emiten líneas del protocolo en
   `Core/Src/main.c`, `Core/Src/shm.c` y el resto de `Core/Src/` (prefijos
   `RAW`, `[HP]`, `T2:`, `[P]`, `PICO`, `[CALIB]`, `DI:`, `ESPECTRO_START`,
   `ESPECTRO_END` y los pares `frecuencia,magnitud`).
2. Localiza en `Interfaz/Interfaz.py` el código que parsea cada una de esas
   líneas.
3. Contrasta ambas listas con `INTERFAZ_PARSING_REFERENCE.md` y
   `docs/protocolo-serie.md`.

Entrega una tabla con una fila por línea del protocolo y columnas: línea,
emitida en (archivo:línea), parseada en (archivo:línea), documentada (sí/no),
estado (`sincronizada`, `solo firmware`, `solo interfaz`, `solo documentación`).

Marca como crítico cualquier línea que el firmware emita y la interfaz no
parsee, o al revés. No propongas comandos de verificación que no existan: en
este proyecto no hay tests ni CI.
