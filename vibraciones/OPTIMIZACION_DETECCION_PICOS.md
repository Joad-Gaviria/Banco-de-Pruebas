# Optimización de Detección de Picos para Golpes de Mesa

## Diagnóstico de Sonnet - Análisis de Problemas

### Problema 1: Umbral Demasiado Alto
- **Síntoma**: `mag_max` muy pequeño (0.00003) pero `SHM_UMBRAL_PICO = 0.0002`
- **Causa**: Calibrado para sísmicos, no para golpes transitorios
- **Solución**: Reducir umbral a 0.00005f (2x más sensible)

### Problema 2: Suavización Destruye Picos
- **Síntoma**: Picos estrechos de golpes se aplanan con media móvil
- **Causa**: `SHM_SMOOTH_WINDOW = 5` promedia 5 bins, perdiendo detalle
- **Solución**: Reducir a 3 bins (mínimo suavizado)

### Problema 3: Welch Diluye Energía
- **Síntoma**: Promediar 8 ventanas con muchas vacías → energía pico se suprime
- **Causa**: Golpe de 1-2 seg en buffer de 23 seg → 80% sin evento
- **Solución**: Reducir a K=4 ventanas (~5 seg) para concentrar energía

### Problema 4: SNR Muy Restrictivo
- **Síntoma**: SNR < 2.5 rechaza picos débiles pero reales
- **Causa**: Golpes de mesa tienen SNR bajo comparado con sísmicos
- **Solución**: Reducir a SNR=1.5f

### Problema 5: Normalización Doble
- **Estado**: **NO EXISTE** en código actual (Welch solo hace 1/256)
- **Nota**: FFT_Normalizar NO se llama en pipeline

---

## Cambios Realizados (3 Jun 2026)

### Core/Inc/shm.h
```c
// ANTES
#define SHM_WELCH_VENTANAS     8        // 23 seg
#define SHM_UMBRAL_PICO        0.00020f // Alto
#define SHM_SMOOTH_WINDOW      5        // Agresivo
#define SHM_SNR_LOCAL_FACTOR   2.5f     // Restrictivo

// AHORA
#define SHM_WELCH_VENTANAS     4        // ~5 seg (optimizado golpes)
#define SHM_UMBRAL_PICO        0.00005f // 4x más sensible
#define SHM_SMOOTH_WINDOW      3        // Mínimo
#define SHM_SNR_LOCAL_FACTOR   1.5f     // Menos restrictivo
```

### Core/Src/main.c
```c
// ANTES
#define BUFFER_LEN 2304  // Para K=8

// AHORA
#define BUFFER_LEN 1280  // Para K=4: 512 + 3*256
```

**Impacto de cambios:**
- ⏱️ Reducción de tiempo de captura: 23 seg → 5 seg
- 📊 Reducción de normalización: No hay cambios reales (Welch ya normalizaba)
- 🎯 Sensibilidad: +400% en umbral, +67% en SNR
- 💾 Reducción de memoria: 2304 → 1280 floats

---

## Estrategia de Diagnóstico (PASO A PASO)

### PASO 1: Verificar mag_max Actual
1. Compila el código con los cambios
2. Golpea la mesa suavemente
3. Mira el log y busca: `[P] mag_max=...`
4. Anota el valor (ej: `0.000035`)

**Si mag_max < umbral:**
→ El problema es el umbral (¡casi seguro!)
→ Ir a PASO 2

### PASO 2: Diagnóstico con Umbral = 0
1. Pon temporalmente en `shm.h`:
   ```c
   #define SHM_UMBRAL_PICO 0.0f
   #define SHM_SNR_LOCAL_FACTOR 1.0f
   ```
2. Recompila
3. Golpea la mesa
4. Mira `[P] Candidatos=X, Aceptados=Y`

**Si Candidatos > 0:**
→ El umbral era el problema
→ Ir a PASO 3

**Si Candidatos = 0:**
→ Problema más profundo (suavización, Welch)
→ Ir a PASO 4

### PASO 3: Calibración del Umbral Real
Con umbral=0, observa `mag_max` de varios golpes:
- Golpe fuerte: mag_max = 0.00045
- Golpe medio: mag_max = 0.00023
- Golpe suave: mag_max = 0.00008

**Nuevo umbral propuesto:**
- Elige el golpe más suave que deseas detectar
- Pon `SHM_UMBRAL_PICO = (mag_max * 0.3)` para margen
  
**Ejemplo:**
```c
// Si golpe suave = 0.00008:
#define SHM_UMBRAL_PICO 0.000024f  // 30% del mínimo
```

### PASO 4: Si Aún Falla (Suavización o Welch)
Prueba estos cambios progresivos:

**4A: Reducir más la suavización**
```c
#define SHM_SMOOTH_WINDOW 1  // Sin suavización (solo 1 bin)
```

**4B: Revisar que Welch está acumulando bien**
Agrega debug en shm.c tras Welch:
```c
printf("  [W] mag_max en espectro bruto: %.8f\r\n", mag_test);
```

**4C: Reducir K a 2 (última opción)**
```c
#define SHM_WELCH_VENTANAS 2
// Y en main.c:
#define BUFFER_LEN 768  // 512 + 1*256
```

---

## Validación Rápida

### Test 1: Golpe de Mesa
```
1. Golpea suavemente la mesa donde está el sensor
2. Observa log:
   ✓ Si [P] Candidatos > 0 → Algoritmo funciona
   ✗ Si [P] Candidatos = 0 → Necesita más ajustes
```

### Test 2: Ruido Ambiente
```
1. SIN golpes, solo ruido ambiental
2. Observa log durante 30 seg:
   ✓ Si [P] Candidatos = 0 → Buena especificidad
   ✗ Si [P] Candidatos > 2 → Muy sensible, aumentar SNR a 2.0
```

### Test 3: Consistencia
```
1. Golpea repetidamente cada 5 seg durante 1 minuto
2. Verifica que:
   ✓ Todos los golpes detectados
   ✓ Picos en ~2-5 Hz (característico de mesa)
   ✗ Variabilidad excesiva → aumentar SHM_WELCH_VENTANAS a 5
```

---

## Tabla de Ajuste Rápido

| Síntoma | Causa | Solución |
|---------|-------|----------|
| No detecta ningún golpe | Umbral alto | ↓ `SHM_UMBRAL_PICO` |
| Detecta mucho ruido | SNR bajo | ↑ `SHM_SNR_LOCAL_FACTOR` |
| Picos aplanados | Suavización agresiva | ↓ `SHM_SMOOTH_WINDOW` a 1 |
| Variabilidad alta | Pocas ventanas | ↑ `SHM_WELCH_VENTANAS` a 5-6 |
| Tarda mucho | Muchas ventanas | ↓ `SHM_WELCH_VENTANAS` a 2-3 |
| Normalización incorrecta | Doble normalización | ✓ No existe en código |

---

## Próximos Pasos

1. **Compilar** con cambios del 3 Jun
2. **Pruebar Test 1** (golpe de mesa)
3. **Notar** valor de `mag_max` en log
4. **Ajustar** `SHM_UMBRAL_PICO` según Test 3
5. **Validar** con Test 2 y 3
6. **Documentar** valores finales en esta guía

---

## Referencia de Valores Recomendados

### Para Golpes de Mesa (Transitorios Débiles)
```c
#define SHM_WELCH_VENTANAS     4
#define SHM_UMBRAL_PICO        0.00005f  // Ajustar según mag_max
#define SHM_SMOOTH_WINDOW      3
#define SHM_SNR_LOCAL_FACTOR   1.5f
#define BUFFER_LEN             1280
```

### Para Monitoreo Sísmico Continuo (Original)
```c
#define SHM_WELCH_VENTANAS     8
#define SHM_UMBRAL_PICO        0.00020f
#define SHM_SMOOTH_WINDOW      5
#define SHM_SNR_LOCAL_FACTOR   2.5f
#define BUFFER_LEN             2304
```

### Para Ambiente Ruidoso
```c
#define SHM_WELCH_VENTANAS     6
#define SHM_UMBRAL_PICO        0.00010f
#define SHM_SMOOTH_WINDOW      5
#define SHM_SNR_LOCAL_FACTOR   2.5f
#define BUFFER_LEN             2048
```

---

## Histórico de Cambios

| Fecha | Cambio | Razón |
|-------|--------|-------|
| 3 Jun 2026 | K=4, Umbral 0.00005, Smooth=3, SNR=1.5 | Optimizar golpes mesa |
| - | Eliminar FFT_Normalizar redundante | No estaba en pipeline |
| - | Buffer 1280 en lugar de 2304 | Concentrar energía transitoria |

---

**Contacto para ajustes:** Revisar `mag_max` en logs y comparar con umbral definido
