# Protocolo serie (USB CDC)

Cómo el firmware habla con la interfaz de escritorio.

## Transporte

- `printf` sale por **USB CDC (HS)**, **no** por UART: `_write()` en
  `Core/Src/main.c` llama a `CDC_Transmit_HS`.
- **USART1 está configurado pero no transporta el protocolo.** No asumir que
  hay un puerto serie físico con los datos.
- La interfaz abre el puerto a **115200** por defecto.

## Gramática de líneas que parsea `Interfaz/Interfaz.py`

| Línea | Contenido |
| --- | --- |
| `[BOOT] ...` | Identificación del firmware y configuración (sensor, N, fs, K, umbral, decimación de RAW) |
| `RAW,x,y,z` | Muestra cruda triaxial, **1 de cada 10 muestras (10 Hz)** |
| `[HP] ...` | Estado del filtro pasa-altos |
| `T1:...` | Inicio del pipeline SHM en el ciclo |
| `T2:...` | Latencia del pipeline; la interfaz la muestra como «Latencia MCU» |
| `[W] Welch: ...` | Una sola línea con n, paso, ventanas y tiempos por ciclo |
| `[P] Deteccion: ...` | Una sola línea con `mag_max`, candidatos, picos y tiempo |
| `[P]   candidato ...` | Candidato aceptado (la interfaz lo usa para el panel de SNR) |
| `[DBG] ...` | Diagnóstico por bin candidato (ver nota más abajo) |
| `ESPECTRO_META,<ciclo>,<N>,<fs>` | Metadatos del bloque, antes de `ESPECTRO_START` |
| `ESPECTRO_START` / `ESPECTRO_END` | Delimitadores del bloque de espectro (texto exacto) |
| `ESPECTRO_FIN,<ciclo>,<n>` | Cierre con el número de bins enviados (verificación) |
| `PICO n: f Hz mag=...` | Pico detectado, con frecuencia y magnitud |
| `PICOS:<n>` | Número de picos del ciclo (la interfaz no lo usa) |
| `[CALIB] ...` | Progreso de calibración de línea base |
| `[POST_EVENTO] ...` | Ciclo posterior a una alerta descartado (buffer contaminado) |
| `DI:<v> Estado:<0\|1\|2> Ciclo:<n>` | Damage Index, estado y ciclo asociado |
| `>>> SANO / VIGILAR / ALERTA` | Texto legible del estado (la interfaz usa `DI:`) |
| `[CMD] ...` | Respuesta a un comando recibido (`CMD:CALIB`, `CMD:RESET`, `CMD:RAW n`, `CMD:UMBRAL`, `CMD:PANTALLA`) |
| `[ESTADO] ...` | Respuesta a `CMD:ESTADO`: calibrado, picos de LB, ciclo, decimación de RAW, umbral efectivo y estado de la pantalla |
| `[DISPLAY] ...` | Trazas del arranque de la pantalla ST7735 |
| `frecuencia,magnitud` | Par del espectro (entre `ESPECTRO_START` y `ESPECTRO_END`) |

### Compatibilidad con la interfaz actual

`ESPECTRO_META`, `ESPECTRO_FIN`, `[BOOT]`, `[W]`, `[P]`, `[CMD]` y `[ESTADO]`
son **aditivas**: `Interfaz/Interfaz.py` ignora las líneas que empiezan por `[`
y las que tienen más de un par `f,m`, así que no hace falta cambiarla para que
siga funcionando. Sí conviene aprovecharlas cuando se rediseñe la interfaz.

`DI:` añade `Ciclo:<n>` al final; el parser actual usa solo las dos primeras
palabras, por lo que sigue funcionando.

### Comandos (USB CDC, terminados en `\n`)

| Comando | Efecto |
| --- | --- |
| `CMD:CALIB` | Reinicia calibración y línea base **sin** reiniciar el MCU (repite warm-up) y reimprime el banner `[BOOT]` |
| `CMD:RESET` | `NVIC_SystemReset()`; el USB se reenumera y hay que reabrir el puerto |
| `CMD:RAW <n>` | RAW pasa a 1 de cada `n` muestras (1–100). `n=1` → 100 Hz |
| `CMD:UMBRAL <g>` | Umbral efectivo de detección de picos, en g; se satura a `1e-6…0.1`. Sin argumento informa el valor actual; `CMD:UMBRAL DEF` vuelve a `SHM_UMBRAL_PICO` (0.002 g) |
| `CMD:PANTALLA <0\|1>` | Activa/desactiva el refresco de la ST7735 (acepta `off`/`on`). Desactivada, el lazo recupera la fs nominal |
| `CMD:ESTADO` | Imprime `[ESTADO]` con el estado actual (calibrado, picos de LB, ciclo, RAW, umbral y pantalla) |
| `CMD:AYUDA` | Lista los comandos |

`CMD:CALIB` es la forma recomendada de hacer mediciones limpias: no toca el
botón, no cambia el número de COM y permite encadenar corridas desde el script.
Además **reimprime el banner `[BOOT]`** (incluido `sensor=`), así que una captura
que empiece a mitad de sesión queda igualmente autodescriptiva.

### Receta de medición limpia

```powershell
python tools/medir.py --etiqueta reposo --pantalla off --umbral 0.0002
```

`--pantalla off` manda `CMD:PANTALLA 0` y `--umbral` manda `CMD:UMBRAL <g>`,
ambos **antes** de `CMD:CALIB`. Con la pantalla apagada el lazo vuelve a
muestrear a la fs nominal (ver [dsp-pipeline](dsp-pipeline.md#1-muestreo)).

### Formato del banner `[BOOT]`

```
[BOOT] fw=MONUMENTA_SPECTRA build=<fecha> <hora>
[BOOT] sensor=<MPU6050|LIS3DSH|NINGUNO> N=512 fs=100 K=4 ovl=50 fmax=20 umbral=0.002000 raw=1/10 pantalla=1
```

- `sensor=` es el sensor **detectado** al arrancar. `NINGUNO` significa que
  fallaron `MPU6050_Init()` y `LIS3DSH_Init()`; en ese caso la placa sigue
  muestreando, pero sin datos válidos.
- `umbral=` es el umbral **efectivo** de detección de picos en g (cambiable con
  `CMD:UMBRAL`). `pantalla=1` indica que el refresco de la ST7735 está activo y,
  por tanto, que la fs real puede ser menor que la nominal.
- `tools/analizar_captura.py` deduce de la **segunda línea** la tasa RAW
  esperada (`fs` / `raw=1/n`); `tools/capturar_serie.py` anota `sensor=` en el
  `.json` de la captura. Mantener ambos campos en esa línea.

### `[DBG]`: desactivada por defecto

`SHM_DEBUG_DETALLE` en `Core/Src/shm.c` vale **0**, así que el firmware **no**
envía `[DBG]` por cada bin candidato (son decenas de líneas por espectro y
pueden saturar el CDC). Ponerlo a `1` solo en banco.

`[DBG]` **no se parsea** en `Interfaz/Interfaz.py`: activarla o desactivarla no
afecta a la interfaz. Las líneas `[P]   candidato ...` sí se usan (panel de
SNR) y nunca se desactivan.

## Regla de sincronización

**Si se cambia cualquier `printf` del protocolo, hay que actualizar en el mismo
cambio:**

1. `Interfaz/Interfaz.py` (parseo y visualización).
2. `INTERFAZ_PARSING_REFERENCE.md` (referencia documental).

Si solo se toca uno de los tres, la interfaz deja de leer datos o muestra
valores incorrectos sin lanzar error.

## Saturación del enlace

- `_write()` espera (máx. 2 ms) a que el CDC libere el endpoint antes de
  devolver, así que ya no se descartan líneas por `USBD_BUSY` ni se reutiliza
  el buffer de `printf` con un paquete en vuelo.
- `RAW` va decimado a **10 Hz** por defecto (`RAW_DECIMACION_DEFECTO = 10`) y
  se puede cambiar en caliente con `CMD:RAW <n>`.
- El `[DBG]` por bin sigue desactivado por defecto (`SHM_DEBUG_DETALLE = 0`).

## Sesiones CSV

Las sesiones exportadas usan las columnas:

```
spectrum_id,timestamp,frequency_hz,magnitude_g,damage_index,estado
```

## Referencias

- `INTERFAZ_PARSING_REFERENCE.md` — referencia detallada del parseo.
- `docs/firmware.md` — configuración USB del microcontrolador.
