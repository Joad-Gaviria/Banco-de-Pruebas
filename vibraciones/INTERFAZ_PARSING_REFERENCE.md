# Referencia de Parsing - Interfaz PyQt6

Banco_Pruebas envía RAW,x,y,z sin filtrar, en g. El encabezado [BOOT] fw=BANCO_PRUEBAS sensor=… fs=100 identifica el sensor y se puede solicitar con CMD:ESTADO. El cliente reconoce este encabezado y conserva su lector RAW. Los mensajes de espectro, calibración e índice de las secciones siguientes documentan únicamente el firmware anterior. Véase [Adquisición USB](docs/adquisicion-usb.md).

## Formatos de UART Esperados por la Interfaz

### 1. Datos en Tiempo Real (Osciloscopio)
```
RAW,<aceleración_X>,<aceleración_Y>,<aceleración_Z>
```
**Ejemplo:** `RAW,0.0263,0.1535,0.9379`

---

### 2. Estado del Filtro HP
```
[HP] Filtro en regimen
```
**Efecto:** Cambia `is_warming_up = False`, lo que cambia el título del gráfico

---

### 3. Latencia de Procesamiento
```
T2:<tiempo> ms
```
**Ejemplo:** `T2:termino en 125 ms`
**Muestra en:** Panel de latencia MCU

---

### 4. Información del Algoritmo de Picos (NUEVA)
```
[P] Candidatos=<N>, Aceptados=<M>, mag_max=<magnitud>
```
**Ejemplo:** `[P] Candidatos=15, Aceptados=3, mag_max=0.000543`

**Campos parseados:**
- `n_candidatos` = cantidad de picos candidatos antes de filtrado
- `n_picos_aceptados` = cantidad de picos aceptados tras filtrado
- `mag_max_espectro` = magnitud máxima del espectro completo

**Mostrado en:** Panel "Algoritmo de Picos"

---

### 5. Tiempo de Detección
```
[P] Detección completada: <N> picos aceptados en <T> ms
```
**Ejemplo:** `[P] Detección completada: 3 picos aceptados en 45 ms`

**Parseado:** `tiempo_deteccion_ms = 45`

**Mostrado en:** Panel "Algoritmo de Picos"

---

### 6. Candidatos Individuales con SNR
```
[P]   candidato <num>: k=<bin> mag=<magnitud> snr=<SNR>
```
**Ejemplo:** `[P]   candidato 3: k=127 mag=0.000345 snr=2.34`

**Conversión interna:**
- `k` (bin) → `freq = k * 100.0 / (2 * 256)` Hz
- Almacena en `picos_con_snr` = lista de (freq, mag, snr)

**Mostrado en:**
- Gráfico FFT: líneas verdes con anotaciones "SNR:X.X"
- Panel de picos: "Picos (SNR): 3.45Hz(SNR:2.3) | 5.12Hz(SNR:1.8) ..."

---

### 7. Picos Finales Detectados
```
PICO <num>: <frecuencia> Hz mag=<magnitud>
```
**Ejemplo:** `PICO 1: 3.45 Hz mag=0.00123`

**Efecto:**
- Procesa espectro acumulado si hay datos en `freqs_tmp`
- Agrega pico a `firmware_peaks` (fallback si no hay SNR)
- Guarda espectro en sesión

---

### 8. Información de Calibración
```
[CALIB] Medicion <N>/5 completada
[CALIB] CALIBRADO
```

**Efecto:**
- Procesa espectro acumulado
- Actualiza `mediciones_calib`
- Si "CALIBRADO": `calibrado = True`

---

### 9. Damage Index
```
DI:<valor> Estado:<estado>
```
**Ejemplo:** `DI:0.0234 Estado:0`

**Estados:**
- `0` = SANO (verde)
- `1` = VIGILAR (naranja)
- `2` = ALERTA (rojo)

---

### 10. Datos de Espectro (Frecuencia, Magnitud)
```
<frecuencia>,<magnitud>
```
**Ejemplo:** `0.39,0.00123`

**Patrón:** Cualquier línea con una coma que no empiece con `[` se parsea como espectro

**Acumulación:** Se guardan en `freqs_tmp` y `mags_tmp`

**Finalización:** Cuando llega un `PICO`, `[CALIB]`, o `ESPECTRO_END`

---

### 11. Marcadores Explícitos (Opcional)
```
ESPECTRO_START
ESPECTRO_END
```

**Efecto:**
- `ESPECTRO_START`: limpia buffers temporales
- `ESPECTRO_END`: guarda espectro acumulado en sesión

---

## Panel de Información - Orden de Aparición

```
┌─────────────────────────────────────────────────────────┐
│ Puerto COM | Baudrate | Conectar | ● Conectado         │
│ Debug: "linea actual" | Reconectando...                 │
│ Espectros: X | DI: Y% | Puntos: Z | Estado: Calibrado  │
├─────────────────────────────────────────────────────────┤
│ DI: Y% | ESTADO | Calibración: X/5 | Latencia: T ms    │
│ Picos: ...                                              │
├─────────────────────────────────────────────────────────┤
│ Candidatos: N | Aceptados: M | Mag Max: X | T: T ms   │
│ Picos (SNR): 3.45Hz(SNR:2.3) | ...                     │
├─────────────────────────────────────────────────────────┤
│              [Guardar Espectro] [Guardar Sesión] [...]  │
├─────────────────────────────────────────────────────────┤
│                                                         │
│  [GRÁFICO FFT CON PICOS DETECTADOS]                     │
│  [GRÁFICO RAW - OSCILOSCOPIO]                           │
│                                                         │
└─────────────────────────────────────────────────────────┘
```

---

## Notas Importantes

1. **Conversión de bins a frecuencia:**
   ```
   freq_hz = k * fs_hz / (2 * N_2)
   donde: fs_hz = 100 Hz, N_2 = 256 (SHM_N / 2)
   ```

2. **Limpieza de picos:** `picos_con_snr` se limpia en `clear_session()` pero NO automáticamente tras cada detección. Verificar si necesita limpieza automática.

3. **Fallback:** Si no llegan `[P]   candidato...` líneas, usa `firmware_peaks` (picos básicos sin SNR)

4. **Colores en gráfico:**
   - Espectro: dorado (#907741)
   - Picos con SNR: verde (#2ECC71)
   - Picos sin SNR: rojo (#E74C3C)
   - Línea mag_max: gris (#95A5A6)

5. **Debug:** `self.lbl_spectrum_debug` muestra conteo de espectros, puntos actuales, DI y estado (debug interno)
