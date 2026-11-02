# CMSIS-DSP vendorizado

Copia **parcial** de [CMSIS-DSP](https://github.com/ARM-software/CMSIS-DSP)
(v1.17.0) que usa el firmware para la FFT real, las operaciones vectoriales y
la fase. Se vendoriza para no depender del gestor de packs de CubeMX/CubeIDE,
que en este proyecto ya falló por `ProjectManager.LibraryCopy=1` y que además
escribe dentro de `Drivers/` (carpeta declarada como generada).

- Versión, tag, commit y fecha: [VERSION.txt](VERSION.txt).
- Licencia: [LICENSE](LICENSE) (Apache-2.0).

## Estructura

```
Include/            cabeceras públicas (arm_math.h, dsp/*.h)
PrivateInclude/     arm_compiler_specific.h y utilidades internas
Source/             solo los .c necesarios (ver abajo)
```

### Archivos fuente incluidos y por qué

| Archivo | Motivo |
| --- | --- |
| `Source/TransformFunctions/arm_rfft_fast_f32.c` | FFT real de `FFT_Calcular()` |
| `Source/TransformFunctions/arm_rfft_fast_init_f32.c` | Inicialización de la RFFT (incluye todos los tamaños) |
| `Source/TransformFunctions/arm_cfft_f32.c` | CFFT interna que usa la RFFT |
| `Source/TransformFunctions/arm_cfft_init_f32.c` | Inicialización de la CFFT para cada tamaño |
| `Source/TransformFunctions/arm_cfft_radix8_f32.c` | Mariposas radix-8 |
| `Source/TransformFunctions/arm_cfft_radix4_f32.c` | Mariposas radix-4 (rama de `arm_cfft_f32`) |
| `Source/TransformFunctions/arm_bitreversal.c` | `arm_bitreversal_f32` |
| `Source/CommonTables/arm_common_tables.c` | Tablas de twiddles y bit-reversal |
| `Source/CommonTables/arm_const_structs.c` | Instancias `arm_cfft_sR_f32_len*` |
| `Source/BasicMathFunctions/arm_mult_f32.c` | Producto vectorial (ventana) |
| `Source/BasicMathFunctions/arm_add_f32.c` | Acumulación de potencia (Welch) |
| `Source/BasicMathFunctions/arm_sub_f32.c` | Resta de media |
| `Source/BasicMathFunctions/arm_scale_f32.c` | Escalado (`1/K`, normalización) |
| `Source/BasicMathFunctions/arm_offset_f32.c` | Resta de DC por offset |
| `Source/StatisticsFunctions/arm_mean_f32.c` | Media por ventana |
| `Source/WindowFunctions/arm_hanning_f32.c` | Generador de ventana Hanning |
| `Source/FastMathFunctions/arm_atan2_f32.c` | Fase por bin |
| `Source/FastMathFunctions/arm_cos_f32.c` | Generación de la ventana si no se usa `arm_hanning_f32` |

`arm_sqrt_f32()` **no** necesita `.c`: es `static inline` en
`Include/dsp/fast_math_functions.h`.

### Lo que deliberadamente NO está

- Los agregadores (`TransformFunctions.c`, `BasicMathFunctions.c`, ...):
  compilarlos junto a los `.c` individuales produce *multiple definition*.
- Las variantes `f16`, `f64`, `q15`, `q31`, `q7`.
- Las rutas NEON, Helium/MVE y Ne10 (el H723 es Cortex-M7 sin Helium).
- `Examples/`, `Testing/`, `PythonWrapper/`, `ComputeLibrary/`.

## Cableado en el proyecto

`.cproject` (configuraciones **Debug** y **Release**) ya tiene:

- Include paths: `../ThirdParty/CMSIS-DSP/Include` y
  `../ThirdParty/CMSIS-DSP/PrivateInclude`.
- `sourceEntries`: entrada `ThirdParty`.

No hace falta definir `ARM_MATH_CM7` ni ningún otro selector de core: desde
CMSIS-DSP 1.10 el core se detecta por los macros del compilador. Tampoco hay
que definir `ARM_MATH_DSP`; se deduce de `__ARM_ARCH_7EM__`.

### Si se regenera `.cproject`

CubeMX/CubeIDE reescribe `.cproject` y **pierde** estas entradas. Tras
regenerar hay que volver a añadir, en ambas configuraciones:

1. Include paths `ThirdParty/CMSIS-DSP/Include` y `.../PrivateInclude`.
2. La carpeta `ThirdParty` como *source folder*.

## Cómo actualizar la copia

1. Clonar el tag nuevo en un directorio temporal:
   `git clone --depth 1 --branch <tag> https://github.com/ARM-software/CMSIS-DSP.git`
2. Reemplazar `Include/` y `PrivateInclude/` completos.
3. Reemplazar los `.c` de la tabla anterior desde `Source/`, conservando la
   misma lista (si un archivo desaparece o cambia de carpeta, ajustar).
4. Actualizar `VERSION.txt`.
5. Compilar y revisar `Debug/Sismografo.map` (las tablas de `arm_common_tables.c`
   son grandes; si el enlazador no las descarta, el flash crece).

## Notas de comportamiento

- `arm_rfft_fast_f32()` **no normaliza**: la escala `1/(SHM_N/2)` sigue en
  `SHM_Welch()`.
- Layout de salida: `out[0]` = DC, `out[1]` = Nyquist, y desde ahí pares
  re/im del bin *k* (`out[2k]`, `out[2k+1]`).
- `arm_hanning_f32()` **genera** la ventana (no la aplica) y usa `2πi/N`.
  La implementación propia usaba `2πi/(N-1)`. Se adoptó la de CMSIS: la
  diferencia en la forma es <0.1 % y no desplaza bins. La línea base se
  recalibra en cada arranque, así que no hay líneas base grabadas que romper;
  solo los CSV de `Sesiones/` cambian en el último decimal de la magnitud.
- No incluye `-O2`: la optimización se controla desde `.cproject`.
