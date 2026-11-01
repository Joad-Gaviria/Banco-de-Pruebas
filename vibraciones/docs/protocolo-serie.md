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
| `RAW,x,y,z` | Muestra cruda triaxial |
| `[HP] ...` | Estado del filtro pasa-altos |
| `T2:...` | Telemetría/estado |
| `[P] ...` | Información de proceso |
| `PICO n: f Hz mag=...` | Pico detectado, con frecuencia y magnitud |
| `[CALIB] ...` | Progreso de calibración de línea base |
| `DI:<v> Estado:<0\|1\|2>` | Damage Index y estado (`0` SANO, `1` VIGILAR, `2` ALERTA) |
| `frecuencia,magnitud` | Par del espectro (entre `ESPECTRO_START` y `ESPECTRO_END`) |
| `ESPECTRO_START` / `ESPECTRO_END` | Delimitadores del bloque de espectro |

## Regla de sincronización

**Si se cambia cualquier `printf` del protocolo, hay que actualizar en el mismo
cambio:**

1. `Interfaz/Interfaz.py` (parseo y visualización).
2. `INTERFAZ_PARSING_REFERENCE.md` (referencia documental).

Si solo se toca uno de los tres, la interfaz deja de leer datos o muestra
valores incorrectos sin lanzar error.

## Saturación del enlace

- Enviar `RAW` a 100 Hz **puede saturar el CDC** y provocar pérdida de líneas
  del espectro.
- La variante respaldada en el ZIP (ver [trampas-y-estado](trampas-y-estado.md))
  limita `RAW` a 1 de cada 50 muestras para evitarlo.

## Sesiones CSV

Las sesiones exportadas usan las columnas:

```
spectrum_id,timestamp,frequency_hz,magnitude_g,damage_index,estado
```

## Referencias

- `INTERFAZ_PARSING_REFERENCE.md` — referencia detallada del parseo.
- `docs/firmware.md` — configuración USB del microcontrolador.
