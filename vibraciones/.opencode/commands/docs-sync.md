---
description: Contrasta AGENTS.md y docs/ con el código real y lista lo desactualizado
agent: planner
---

Comprueba que la documentación refleja el código. **Solo lectura**: reporta, no
edites.

1. Extrae del código las constantes y parámetros documentados:
   `INTERVALO_MUESTREO_MS`, `HP_ALPHA`, `SHM_N`, `SHM_WELCH_VENTANAS`,
   `BUFFER_LEN`, los parámetros de detección de picos de `Core/Inc/shm.h` y las
   constantes `CALIB_*` de `Core/Src/main.c`.
2. Compáralos con `docs/dsp-pipeline.md` y con `AGENTS.md`.
3. Revisa que `docs/protocolo-serie.md` coincida con los `printf` reales.
4. Revisa que `docs/firmware.md` coincida con el build: qué archivos se
   compilan, sensores y periféricos.
5. Revisa que los enlaces relativos entre `docs/*.md` apunten a archivos y
   anclas existentes.

Entrega una lista de discrepancias con formato: documento, línea, qué dice,
qué debería decir, archivo de código de referencia. Si algo no se puede
verificar sin compilar o sin hardware, dilo y no lo marques como error.

No inventes comandos de verificación: el proyecto no tiene tests, CI ni lint.
