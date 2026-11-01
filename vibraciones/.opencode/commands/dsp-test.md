---
description: Intenta validar el pipeline DSP; hoy no existe arnés de pruebas, así que reporta qué falta
agent: planner
---

Quieres validar el pipeline DSP (muestreo → pasa-altos → Hanning → FFT →
Welch → detección de picos → DI).

**Estado actual: no existe arnés de pruebas en este repositorio.** No hay
tests, ni CI, ni lint, ni espectro de referencia, ni script que ejecute el
pipeline fuera del firmware. No inventes comandos ni supongas que existen.

Haz lo siguiente:

1. Confirma y reporta ese estado (busca en el repo cualquier test, script de
   validación o fixture; si no hay, dilo con las rutas que revisaste).
2. Propón, **sin implementarlo**, un arnés mínimo de pruebas doradas:
   - qué señal sintética usar (por ejemplo, una senoidal de frecuencia conocida
     muestreada a 100 Hz),
   - qué salida congelar como referencia (frecuencia del pico y magnitud),
   - dónde viviría (`tests/` o `Analisis_VIbracional/`),
   - qué dependencias harían falta y si ya están en `requirements.txt`.
3. Señala la dificultad principal: el pipeline vive en C dentro del firmware y
   el análisis offline es Python, así que hay que decidir si se porta el
   algoritmo o se valida contra capturas reales de `Sesiones/`.
4. Enumera las decisiones que debe tomar el usuario antes de escribir código.

No modifiques archivos. Termina con una propuesta de siguientes pasos, no con
una implementación.
