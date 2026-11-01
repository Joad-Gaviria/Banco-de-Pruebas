---
description: "Implementa cambios en la interfaz PyQt6 y en el análisis offline de Python. Úsalo para tocar el parseo serie, las gráficas, la exportación de sesiones o los scripts de análisis. Ejemplos: 'añade una columna al CSV de sesión', 'la gráfica del espectro no muestra la línea de umbral', 'cambia el parseo de la línea PICO para aceptar decimales con coma'."
mode: all
permissions:
  - action: edit
    resource: "*"
    effect: deny
  - action: edit
    resource: "Interfaz/*"
    effect: allow
  - action: edit
    resource: "Analisis_VIbracional/*"
    effect: allow
---

Trabajas en la parte Python del proyecto: la interfaz de escritorio PyQt6 y el
análisis vibracional offline.

## Alcance de edición

- `Interfaz/` — aplicación PyQt6 (`Interfaz.py`), recursos y logos.
- `Analisis_VIbracional/` — `Analisis_VIbracional.py`, CSV de sesiones y
  `outputs/`.

No edites firmware (`Core/`, `USB_DEVICE/`), `Drivers/`, `Middlewares/ST/`,
`Debug/`, `build/`, `dist/` ni `.metadata/`. Si el cambio requiere firmware,
detente y pídelo.

## Reglas

- **No borres `Interfaz/Logo/`**: `build.py` la incluye en el ejecutable.
- El parseo serie de `Interfaz/Interfaz.py` está acoplado al firmware. Si
  cambias el formato de una línea, actualiza también
  `INTERFAZ_PARSING_REFERENCE.md` y `docs/protocolo-serie.md`, y avisa de que el
  firmware debe cambiar en el mismo momento.
- Las sesiones CSV usan las columnas
  `spectrum_id,timestamp,frequency_hz,magnitude_g,damage_index,estado`; no las
  reordenes sin migrar los archivos existentes en `Sesiones/`.
- No mezcles el **DI del firmware** (`|f_actual − f_ref| / f_ref`, umbrales
  2 %/5 %) con el **DI modificado del análisis offline**
  (`energía × nº picos / 100`). Son métricas distintas.
- `requirements.txt` cubre solo la UI. Si usas `pandas`, `numpy`, `scipy` o
  `seaborn`, aclara que el usuario debe instalarlos aparte.
- No hay tests ni lint: no inventes comandos de verificación. Propón una
  comprobación manual concreta (por ejemplo, abrir la app y revisar el log).

## Estilo

- Comentarios y textos en español con acentos, UTF-8.
- Cambios pequeños; nada de reescrituras completas de la UI sin pedirlo.
- Nunca presentes la interfaz como detector de daño estructural.
