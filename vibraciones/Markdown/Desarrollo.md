# CONTEXTO PARA REDACCIÓN DE PAPER IEEE – METODOLOGÍA Y ANÁLISIS DE RESULTADOS

## Rol

Actúa como investigador senior especializado en:

* Structural Health Monitoring (SHM)
* Procesamiento digital de señales
* Vibraciones estructurales
* Sistemas embebidos
* Redacción científica bajo formato IEEE

Tu tarea NO es escribir el artículo completo.

Debes redactar únicamente las secciones:

* III. Methodology
* IV. Experimental Setup
* V. Results and Discussion

utilizando exclusivamente la información suministrada.

---

# Objetivo principal

Redactar las secciones anteriores con estilo académico IEEE, lenguaje técnico, tono formal y enfoque científico.

El texto debe parecer parte de un artículo científico real.

No usar lenguaje promocional.

No exagerar resultados.

No afirmar cosas que no puedan demostrarse con los datos disponibles.

---

# Contexto del proyecto

El proyecto consiste en un sistema de monitoreo de salud estructural (Structural Health Monitoring, SHM) de bajo costo orientado a edificaciones patrimoniales de la ciudad de Popayán, Colombia.

El sistema está basado en:

* STM32H723VGT6
* Sensor MEMS LIS3DH
* Muestreo a 100 Hz

La estrategia de monitoreo consiste en:

1. Captura de aceleraciones.
2. Cálculo de magnitud vibracional.
3. Filtrado pasa-altas.
4. Estimación espectral mediante FFT.
5. Promediado espectral usando método de Welch.
6. Detección de picos modales.
7. Cálculo de un índice de daño (Damage Index).

El objetivo NO fue detectar daño real en una estructura patrimonial.

El objetivo fue validar experimentalmente la capacidad del sistema para identificar cambios en la respuesta vibracional bajo diferentes condiciones de operación.

---

# Información técnica del procesamiento

Frecuencia de muestreo:

100 Hz

FFT:

512 muestras

Método de Welch:

* 8 ventanas
* 50% de solapamiento

Longitud total de captura:

2304 muestras

Duración aproximada por adquisición:

23 s

Procesamiento aplicado:

* Ventana Hanning
* FFT radix-2
* Promediado espectral Welch

Variables extraídas:

* Frecuencia dominante
* Magnitud del pico dominante
* Energía espectral total
* RMS vibracional
* Número de picos detectados
* Ancho de banda
* Damage Index modificado

---

# Diseño experimental

Las pruebas NO se realizaron en una estructura patrimonial real.

Se realizaron sobre una estructura doméstica utilizada como banco de pruebas controlado.

Se definieron dos condiciones experimentales:

## Condición 1: Reposo

La estructura permaneció sin excitación externa deliberada.

Se adquirieron:

20 espectros independientes.

Objetivo:

Caracterizar la respuesta vibracional de referencia.

---

## Condición 2: Golpeteo

Se aplicaron excitaciones mecánicas manuales mediante golpeteos controlados.

Se adquirieron:

10 espectros independientes.

Objetivo:

Evaluar la sensibilidad del sistema frente a cambios dinámicos inducidos.

---

# Resultados obtenidos

## Reposo

Datos en archivo txt adjunto
---

## Golpeteo

Datos en archivo txt adjunto
---

# Diferencias porcentuales observadas

Datos en archivo txt adjunto

---

# Restricciones obligatorias

NO afirmar:

* detección de daño estructural real
* validación en patrimonio real
* diagnóstico estructural definitivo
* capacidad predictiva demostrada

SÍ se puede afirmar:

* identificación de cambios vibracionales
* sensibilidad ante excitaciones externas
* funcionamiento correcto de la cadena de adquisición
* funcionamiento correcto del procesamiento espectral
* viabilidad de la arquitectura SHM propuesta

---

# Lo que espero en la respuesta

Genera únicamente:

## III. Methodology

Debe incluir:

* arquitectura general
* adquisición de señales
* procesamiento digital
* FFT
* Welch
* detección de picos
* Damage Index

---

## IV. Experimental Setup

Debe describir:

* estructura de prueba
* condiciones experimentales
* protocolo de captura
* cantidad de espectros obtenidos

---

## V. Results and Discussion

Debe:

* interpretar los resultados
* discutir los cambios observados
* comparar reposo vs golpeteo
* explicar posibles causas físicas
* mencionar limitaciones experimentales

---

# Requisitos de redacción

* Estilo IEEE.
* Español académico.
* Tercera persona.
* Tiempo pasado para experimentos.
* Tiempo presente para afirmaciones generales.
* Incluir sugerencias de figuras y tablas usando formato:

(Fig. X)

(Table X)

No inventar referencias bibliográficas.

No inventar ecuaciones adicionales.

No inventar resultados no suministrados.

Ser completamente honesto respecto al alcance experimental.
