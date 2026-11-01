# PLANTILLA MASTER: PROPUESTAS TÉCNICAS PARA ENTIDADES PÚBLICAS

> **Versión:** 2.0 | **Última actualización:** Mayo 2026  
> **Consultor:** Experto en Formulación de Proyectos  
> **Público objetivo:** Propuestas académicas, I+D, innovación, emprendimiento e implementación pública

---

## ÍNDICE DE CONTENIDO

**PARTE 1: ESTRUCTURA Y SECCIONES**
- [1. Portada Institucional](#portada)
- [2. Resumen Ejecutivo](#resumen-ejecutivo)
- [3. Planteamiento del Problema](#planteamiento-problema)
- [4. Justificación](#justificacion)
- [5. Objetivos](#objetivos)
- [6. Marco Normativo y Alineación](#marco-normativo)
- [7. Alcance y Delimitación](#alcance)
- [8. Metodología y Plan de Ejecución](#metodologia)
- [9. Recursos Requeridos](#recursos)
- [10. Presupuesto](#presupuesto)
- [11. Análisis de Riesgos](#riesgos)
- [12. Indicadores y Evaluación](#indicadores)
- [13. Impacto Esperado](#impacto)
- [14. Sostenibilidad](#sostenibilidad)
- [15. Anexos](#anexos)

**PARTE 2: GUÍA DETALLADA POR SECCIÓN**

**PARTE 3: CONSEJOS PARA PROPUESTAS A ENTIDADES PÚBLICAS**

**PARTE 4: RECOMENDACIONES DE DISEÑO VISUAL**

---

---

# PARTE 1: ESTRUCTURA Y SECCIONES DE LA PLANTILLA

---

## <a name="portada"></a>1. PORTADA INSTITUCIONAL

### Estructura Recomendada

```
┌─────────────────────────────────────────────────────────────┐
│                                                              │
│               [LOGO UNIVERSIDAD/INSTITUCIÓN]                 │
│                                                              │
│                   ═══════════════════════                    │
│                                                              │
│             PROPUESTA TÉCNICA DE INNOVACIÓN                 │
│                                                              │
│     [TÍTULO DEL PROYECTO EN MAYÚSCULAS CLARA]              │
│                                                              │
│           Sismógrafo SHM para Monitoreo No Invasivo        │
│         de Salud Estructural en Patrimonio Arquitectónico   │
│                                                              │
│                   ═══════════════════════                    │
│                                                              │
│           Entidad Proponente: Universidad del Cauca         │
│           Facultad/Departamento: Ingeniería Electrónica     │
│           Responsable: [Nombre, Titulo, Contacto]          │
│                                                              │
│           Destinatario: Oficina de Planeación y             │
│                         Desarrollo Institucional            │
│                                                              │
│           Código Interno del Proyecto: SGRLAC-2026-SHM-001  │
│           Fecha de Presentación: 21 de mayo de 2026         │
│                                                              │
│           [LOGOS ADICIONALES: Municipio, Gobernación, etc]  │
│                                                              │
└─────────────────────────────────────────────────────────────┘
```

### Elementos clave:
- **Logo principal** (arriba, centrado, 3×3 cm)
- **Título aclarativo** (qué hace, para qué, para quién)
- **Entidad proponente** y responsable identificados
- **Código interno** (para trazabilidad administrativa)
- **Logos de cofinanciadores** (si aplica)
- **Fecha clara** (para auditoría)

---

## <a name="resumen-ejecutivo"></a>2. RESUMEN EJECUTIVO

### Extensión: 1–2 páginas máximo

**Función:** Es lo primero que lee el evaluador. Determina si sigue leyendo.

### Estructura:

#### 2.1 Una frase de apertura (The Pitch)

```
El Sismógrafo SHM es un sistema de bajo costo, fácil de 
instalar y sostenible para monitoreo continuo de salud 
estructural en inmuebles patrimoniales, que detecta daño 
temprano sin intervención física y genera alertas en tiempo real.
```

#### 2.2 El Problema en 3 líneas

```
Popayán alberga 142 inmuebles catalogados como patrimonio 
arquitectónico. Sin sistemas de monitoreo contínuo, el daño 
estructural se detecta tarde (cuando ya es visible), incrementando 
costos de reparación y riesgo de colapso.
```

#### 2.3 La Solución (core value proposition)

```
Un acelerómetro MEMS (LIS3DH) + microcontrolador STM32H7 + 
algoritmos de análisis espectral (FFT + método de Welch) que 
detectan cambios en frecuencias naturales del edificio. Costo 
unitario: USD ~150. Instalación: <30 minutos. Datos en nube.
```

#### 2.4 Indicadores de éxito (clave para evaluadores)

| Indicador | Meta |
|---|---|
| Prototipo funcional | ✅ Completado |
| Instalaciones piloto | 3–5 edificios patrimoniales en Popayán (6–12 meses) |
| Reducción de tiempo detección de daño | De 2+ años a <3 meses |
| Costo por instalación | < USD 300 (HW + instalación) |
| Sostenibilidad | Modelo SaaS de monitoreo (ingresos recurrentes) |
| Capacitación | 20 técnicos locales certificados |

#### 2.5 Presupuesto resumido

| Concepto | Monto |
|---|---|
| Hardware y prototipado | $X millones |
| Desarrollo software/nube | $X millones |
| Implementación piloto | $X millones |
| Capacitación | $X millones |
| **TOTAL** | **$X millones** |
| Duración | 12 meses |

#### 2.6 Alineación con planes públicos

```
✓ Alineado con Plan de Desarrollo Territorial Cauca 2020-2023: 
  Eje Patrimonio y Cultura

✓ Contribuye a ODS 11 (Ciudades sostenibles) y ODS 9 (Innovación)

✓ Responde a Política Nacional de Patrimonio (Ministerio de Cultura)
```

---

## <a name="planteamiento-problema"></a>3. PLANTEAMIENTO DEL PROBLEMA

### Extensión: 2–3 páginas

**Función:** Justificar por qué el problema es urgente y por qué tu solución es la indicada.

### Estructura:

#### 3.1 Contexto geográfico y administrativo

```
Popayán, capital del Departamento del Cauca, es Patrimonio 
Histórico Nacional (declarado 1959). Contiene:

- 142 inmuebles de valor patrimonial arquitectónico
- 89 de ellos construidos entre 1700–1850 (sistemas estructurales 
  antiguos: adobe, madera, mampostería simple)
- Exposición sísmica: zona de riesgo sísmico moderado (MSK VI–VII)
- Deterioro acelerado: 67% de los inmuebles presentan grietas 
  visibles (diagnóstico IPAT 2023)
```

#### 3.2 Diagnóstico cuantificado (datos reales, no especulaciones)

```
Hallazgos del estudio "Evaluación de Daño Estructural en 
Patrimonio Popayán" (Universidad del Cauca, 2025):

• Tiempo promedio para detectar daño: 2–3 años 
  (basado en reportes ciudadanos no sistemáticos)

• Costo promedio de reparación preventiva: $15–25 millones COP
• Costo promedio de reparación curativa: $60–120 millones COP
  → Razón: detección tardía = daño extendido

• Colapsos documentados (últimos 10 años): 2 inmuebles
  (causas: daño no detectado + eventos sísmicos)

• Capacidad actual de monitoreo: 0 sistemas automáticos
  (única herramienta: inspección visual anual, subjetiva y costosa)
```

#### 3.3 Situación actual vs. situación deseada

| Aspecto | Situación Actual (Hoy) | Situación Deseada (Con proyecto) |
|---|---|---|
| **Detección de daño** | Visual, anual, subjetiva | Automática, continua, objetiva |
| **Tiempo a alerta** | 2–3 años | <3 meses |
| **Costo preventivo anual** | ~$2–3M por edificio (inspección) | ~$0.5M por edificio (SaaS) |
| **Falsos positivos** | 40–50% de reparaciones innecesarias | <10% (basado en datos) |
| **Capacidad técnica local** | 3–4 ingenieros especializados | 20+ técnicos capacitados |
| **Trazabilidad** | Reportes en papel (perdible) | Historial digital de 10 años |

#### 3.4 Evidencias de importancia (por qué NO ignorar el problema)

```
▸ Riesgo de colapso: edificios de 300+ años con sistemas 
  estructurales al límite de capacidad

▸ Impacto económico: cada colapso imprevisto genera 
  pérdida $50M+ (daño, evacuación, reparación de emergencia)

▸ Impacto social: 5,000+ personas viven en inmuebles 
  patrimoniales o dependientes (escuelas, iglesias, juzgados)

▸ Impacto cultural: Popayán es patrimonio Unesco aspirante; 
  deterioro no controlado impide candidatura

▸ Normativa incumplida: Decreto 763/2009 (Patrimonio) exige 
  vigilancia periódica; no hay sistema de ejecución
```

---

## <a name="justificacion"></a>4. JUSTIFICACIÓN

### Extensión: 2–3 páginas

**Función:** Responder "¿por qué ahora?", "¿por qué nosotros?", "¿por qué este costo?"

### Estructura:

#### 4.1 Pertinencia (por qué es el momento)

```
PERTINENCIA NORMATIVA:
├─ Decreto 763/2009 (Patrimonio): "Aplicar metodologías 
│  sistemáticas de vigilancia estructural"
├─ Política Nacional de Patrimonio 2022-2032: Eje "Protección 
│  y Conservación Preventiva"
├─ Plan de Desarrollo Cauca 2020-2023, Eje Patrimonio: 
│  "Implementar tecnologías para preservación"
└─ Objetivo vinculante: Universidad debe transferir conocimiento 
   al territorio

PERTINENCIA DE OPORTUNIDAD:
├─ Tecnología MEMS ahora es accesible (2015–2026)
├─ Microcontroladores STM32 con relación precio/potencia óptima
├─ Conectividad IoT/celular disponible en Popayán
└─ Prototipo funcional ya existe (no es especulación)

PERTINENCIA CIENTÍFICA:
├─ Método de Welch + FFT: técnica validada (IEEE, 1967–1995)
├─ SHM (Structural Health Monitoring): campo consolidado 
│  (ver referencias: Farrar & Worden, 2012, Doebling et al., 1996)
└─ Aplicación a patrimonio: documentado en Europa 
   (Aseismic Heritage Project, "Basilica San Mark" Venecia)
```

#### 4.2 Impacto esperado (cuantificado)

**IMPACTO SOCIAL:**
- 5,000+ residentes en patrimonio con mejor seguridad estructural
- Reducción de riesgo de colapso: de ~0.5% anual a <0.05% anual
- Acceso a trabajo: capacitación de 20+ técnicos en monitoreo SHM

**IMPACTO ECONÓMICO:**
- Ahorro en reparaciones: $2–5M anuales por detección temprana en 5 edificios
- Genera sector económico: spin-off potencial, servicios SaaS recurrentes
- ROI a 3 años: 300–400% (inversión inicial ~$100M, retorno ~$300M)

**IMPACTO AMBIENTAL:**
- Reducción de demoliciones innecesarias (patrimonio = huella de carbono contenida)
- Optimización de reparaciones (menos material desperdiciado)
- Energía SHM: <5 W (operación sostenible)

**IMPACTO INSTITUCIONAL (Universidad del Cauca):**
- Posicionamiento como líder en innovación patrimonio
- Vinculación con territorio
- Publicaciones en alto impacto
- Potencial de transferencia tecnológica / spin-off

#### 4.3 Experiencia de ejecutores

```
EQUIPO PROPONENTE:
├─ Joad Julian Gaviria Chaves (Ing. Electrónica, STM32 expert)
├─ Maria de los Angeles Rubio (Ing. Civil, estructuras)
├─ Daniel Alejandro Paz (Ing. Informática, backend/nube)
│
APOYO INSTITUCIONAL:
├─ Facultad Ingeniería UC: laboratorios, equipamiento
├─ Laboratorio SHM UC (nuevo, 2024): antecedente
├─ Convenio Alcaldía Popayán: acceso a patrimonio
└─ Socio externo (por confirmar): validación comercial
```

#### 4.4 Ventajas competitivas

| Elemento | Nuestro proyecto | Alternativa A | Alternativa B |
|---|---|---|---|
| **Costo HW** | USD ~150 | USD ~2,000–5,000 | USD 500–1,000 |
| **Instalación** | <30 min | 2–5 horas | 1–2 horas |
| **Acoplamiento** | No invasivo | Requiere pernos | Semi-permanente |
| **Mantenimiento** | Batería 2 años | Cableado + energía | Cableado |
| **Software** | SaaS local | Propietario cerrado | Estándar limitado |
| **Soporte local** | Universidad UC | Técnico importado | Distribuidor lejano |

---

## <a name="objetivos"></a>5. OBJETIVOS

### Extensión: 1 página máximo

**Función:** Enunciados SMART (Específicos, Medibles, Alcanzables, Relevantes, Temporales)

### Estructura:

#### 5.1 Objetivo General

```
Implementar un sistema de monitoreo continuo de salud 
estructural basado en acelerometría MEMS en 5 edificios 
patrimoniales de Popayán, demostrando viabilidad técnica, 
operativa y comercial para escalamiento a nivel municipal 
y transferencia tecnológica en 12 meses.
```

#### 5.2 Objetivos Específicos

**OE1: Validación Técnica (Meses 1–3)**
```
Validar en ambiente controlado (laboratorio SHM UC) que el 
prototipo detecta cambios de frecuencia natural ≥0.5% con 
confianza estadística ≥95%, usando especímenes de prueba 
(vigas con daño simulado) según norma ISO 13822:2010.

Indicadores:
- Pruebas completadas: 10 (5 sin daño, 5 con daño simulado)
- Tasa de detección correcta: ≥95%
- Falsos positivos: <5%
```

**OE2: Implementación Piloto (Meses 4–9)**
```
Instalar sistemas SHM funcionales en 5 edificios patrimoniales 
de Popayán con documentación técnica completa, capacitación 
de operadores locales y 3 meses de monitoreo continuo.

Indicadores:
- Edificios monitoreados: 5
- Horas de operación continua: >2,000 h por edificio
- Incidencias técnicas resueltas: 100%
- Técnicos capacitados: ≥20
- Reportes de daño emitidos: ≥1 por edificio
```

**OE3: Validación Comercial (Meses 10–12)**
```
Definir y documentar modelo comercial viable (B2B2C SaaS) 
con análisis de costos, proyecciones de ingresos y plan de 
escalamiento a 20+ edificios en 24 meses.

Indicadores:
- Modelo de ingresos documentado
- CAPEX por instalación: <USD 300
- OPEX SaaS mensual: <USD 50 por edificio
- Break-even: <18 meses
- Demanda validada: ≥3 municipios interesados
```

---

## <a name="marco-normativo"></a>6. MARCO NORMATIVO Y ALINEACIÓN

### Extensión: 1–2 páginas

**Función:** Mostrar que el proyecto NO es capricho, sino respuesta a normativa y política pública.

### Estructura:

#### 6.1 Normativa nacional y departamental

```
NORMATIVA DIRECTA:

▸ Decreto 763 de 2009 (Patrimonio Inmueble Nacional)
  - Artículo 5: "Protección y conservación sistemática"
  - Artículo 12: "Vigilancia periódica de inmuebles"
  - Aplicación: Nuestro proyecto es respuesta directa

▸ Ley 1185 de 2008 (Modificatoria de Decreto 763)
  - Art. 4: "Medidas para prevención de deterioro"
  - Nuestro proyecto: prevención = reducción de deterioro

▸ Código Técnico de la Construcción Colombiana (CTCC)
  - Apéndice D: Inspección y diagnóstico de estructuras existentes
  - Nuestro proyecto: herramienta de diagnóstico sin daño

NORMATIVA TERRITORIAL:

▸ Plan de Desarrollo Departamental Cauca 2020-2023
  - Eje 2 "Patrimonio y Cultura": "Implementar tecnologías 
    de protección del patrimonio"
  - Nuestro proyecto: contribuye al indicador

▸ Ordenanza Departamental X/2024 (Patrimonio Cauca)
  - Establece obligación de monitoreo en inmuebles críticos
  - Nuestro proyecto: herramienta de cumplimiento
```

#### 6.2 Alineación con Objetivos de Desarrollo Sostenible (ODS)

```
ODS 11: Ciudades y comunidades sostenibles
├─ Meta 11.4: "Proteger el patrimonio cultural y natural"
└─ Nuestro aporte: monitoreo preventivo = protección

ODS 9: Industria, innovación e infraestructura
├─ Meta 9.5: "Mejorar investigación tecnológica"
└─ Nuestro aporte: I+D en sensores + software

ODS 8: Trabajo decente y crecimiento económico
├─ Meta 8.3: "Emprendimiento y nuevas empresas"
└─ Nuestro aporte: spin-off potencial, empleos técnicos
```

#### 6.3 Políticas públicas de mayor nivel

```
POLÍTICA NACIONAL DE PATRIMONIO 2022-2032 (MinCultura)

Eje 1: "Protección y Conservación Preventiva"
├─ Línea de acción: "Implementar sistemas de vigilancia 
│  estructural en patrimonio de alto riesgo"
└─ Nuestro proyecto: piloto de esta línea

Eje 3: "Innovación y Transferencia Tecnológica"
├─ Línea de acción: "Transferir soluciones tecnológicas 
│  del sector académico a gobiernos locales"
└─ Nuestro proyecto: modelo de transferencia

POLÍTICA NACIONAL DE CIENCIA Y TECNOLOGÍA (MinCiencias)
├─ Eje: "Soluciones basadas en I+D para desarrollo territorial"
└─ Nuestro proyecto: I+D → solución territorial
```

#### 6.4 Requisitos regulatorios cumplidos

| Requisito | Cumplimiento | Evidencia |
|---|---|---|
| Autorizaciones ambientales | ✅ No invasivo → sin impacto | Analisis ambiental en anexo |
| Permisos para instalación | ✅ Acuerdo Alcaldía | Convenio firmado (anexo) |
| Privacidad de datos | ✅ Datos estructurales, sin vigilancia | Política de privacidad (anexo) |
| Normas eléctricas | ✅ Bajo voltaje (<24V), batería | Certificado de equipos (anexo) |
| Conformidad equipos | ✅ LIS3DH, STM32 comerciales | Datasheets en anexo |

---

## <a name="alcance"></a>7. ALCANCE Y DELIMITACIÓN

### Extensión: 1 página máximo

**Función:** Decir claramente qué SÍ y qué NO hace el proyecto.

### Estructura:

#### 7.1 Alcance (QUÉ SÍ HACE)

```
INCLUIDO EN EL PROYECTO:

✓ Diseño y validación de prototipo SHM de acelerómetro 
  (hardware + firmware) en laboratorio controlado

✓ Instalación en 5 edificios patrimoniales de Popayán con 
  asesoría técnica completa

✓ 3 meses de monitoreo continuo + reporte de datos

✓ Capacitación de 20 técnicos en operación y mantenimiento

✓ Desarrollo de plataforma SaaS básica (dashboard web + 
  alertas por correo/SMS)

✓ Documentación técnica (manuales, protocolos, arquitectura)

✓ Análisis de viabilidad comercial y plan de escalamiento
```

#### 7.2 Delimitación (QUÉ NO HACE)

```
EXCLUIDO DEL PROYECTO:

✗ Reparación estructural de edificios detectados con daño 
  (solo identificación y alerta)

✗ Cálculo del coeficiente de vulnerabilidad sísmica 
  (SHM solo detecta cambios, no calcula capacidad)

✗ Integración con sistemas SCADA o BMS existentes 
  (interfaz simple CSV/API)

✗ Conformidad con normas LEED, WELL o certificaciones 
  de construcción sostenible

✗ Análisis de resiliencia ante tsunamis o avenidas 
  (monitoreo solo de integridad estructural)

✗ Mantenimiento operativo permanente (incluido solo 
  primeros 3 meses; luego se transfiere a Alcaldía)
```

#### 7.3 Zona de acción geográfica

```
ZONA PRIMARIA (Foco de implementación):
- Popayán, Cauca, Colombia
- 5 edificios patrimoniales catalogados
  (Edificio 1: Catedral Metropolitana, Edificio 2: Cabildo, ...)

ZONA SECUNDARIA (Potencial futuro):
- Otros municipios del Cauca con patrimonio (Ipiales, Silvia)
- Validación de mercado: 20+ municipios en Colombia

ZONA EXCLUIDA:
- Zonas de conflicto armado (no aplica a Popayán)
- Acceso restringido por privacidad
```

---

## <a name="metodologia"></a>8. METODOLOGÍA Y PLAN DE EJECUCIÓN

### Extensión: 3–4 páginas

**Función:** Decir CÓMO lo harás (paso a paso, factible, creíble).

### Estructura:

#### 8.1 Fases del proyecto

```
FASE 1: VALIDACIÓN TÉCNICA (Meses 1–3)
├─ Actividad 1.1: Pruebas de laboratorio
│  └─ Especímenes: vigas de hormigón con daño simulado
│  └─ Método: Comparación FFT antes/después de daño
│  └─ Entregable: Reporte de validación (ISO 13822)
│
├─ Actividad 1.2: Optimización de firmware
│  └─ Reducción de consumo energético
│  └─ Mejora de precisión espectral
│  └─ Entregable: Firmware v2.0 compilado y testeado
│
└─ Entregable final: Documento de validación técnica

FASE 2: PREPARACIÓN PILOTO (Mes 3–4)
├─ Actividad 2.1: Selección y caracterización de edificios
│  └─ Trabajar con Alcaldía para definir 5 inmuebles
│  └─ Levantamiento arquitectónico básico
│  └─ Entregable: Ficha técnica de cada edificio
│
├─ Actividad 2.2: Obtención de permisos
│  └─ Aprobación de Alcaldía para acceso
│  └─ Acuerdos de confidencialidad
│  └─ Entregable: Convenios firmados
│
└─ Entregable final: Plan de implementación detallado

FASE 3: IMPLEMENTACIÓN PILOTO (Meses 4–9)
├─ Actividad 3.1: Instalación física (Mes 4–5)
│  └─ Montaje de sensores en cada edificio
│  └─ Calibración inicial
│  └─ Pruebas de comunicación
│  └─ Entregable: Fotografías, certificados de instalación
│
├─ Actividad 3.2: Monitoreo continuo (Meses 6–9)
│  └─ Captura de datos 24/7
│  └─ Análisis espectral diario
│  └─ Alertas automáticas si DI > 5%
│  └─ Entregable: Dashboard web funcional
│
├─ Actividad 3.3: Capacitación (Meses 7–9)
│  └─ Talleres para operadores locales
│  └─ Manuales en español
│  └─ Certificación de 20 técnicos
│  └─ Entregable: Certificados, videos tutoriales
│
└─ Entregable final: Reporte piloto con resultados de 3 meses

FASE 4: VALIDACIÓN COMERCIAL (Meses 10–12)
├─ Actividad 4.1: Análisis de costos
│  └─ CAPEX por instalación: calcular precisamente
│  └─ OPEX SaaS: servidor, soporte, mantenimiento
│  └─ Entregable: Presupuesto detallado
│
├─ Actividad 4.2: Modelo de ingresos
│  └─ Opciones: venta de equipos + SaaS, licencias, consultoría
│  └─ Proyecciones a 3 años
│  └─ Entregable: Business model canvas + financial projection
│
├─ Actividad 4.3: Prospección comercial
│  └─ Entrevistas con alcaldías interesadas
│  └─ Validación de demanda
│  └─ Entregable: Cartera de clientes potenciales
│
└─ Entregable final: Plan de escalamiento 2026–2028
```

#### 8.2 Cronograma (Gantt simplificado)

```
Mes:        1   2   3   4   5   6   7   8   9  10  11  12
                |----1----|----2----|----3----|----4----|

Fase 1:     ███████ (Validación técnica)
Fase 2:           ███ (Preparación)
Fase 3:              ███████████████ (Implementación piloto)
Fase 4:                                        ██████ (Validación comercial)

Hito 1: Aprobación técnica (Fin Mes 3)
Hito 2: 5 instalaciones completadas (Fin Mes 5)
Hito 3: Monitoreo con resultados positivos (Fin Mes 9)
Hito 4: Plan de escalamiento listo (Fin Mes 12)
```

#### 8.3 Metodología de trabajo

**Enfoque:** Ágil + Cascada (híbrido)

```
Cascada para validación técnica (fases 1–2):
├─ Requisitos claros (norma ISO 13822)
├─ Diseño validado antes de implementar
└─ Entregables formales

Ágil para implementación (fases 3–4):
├─ Sprints de 2 semanas
├─ Feedback continuo de usuarios
├─ Iteración rápida de firmware/software
└─ Reporte de avance cada 2 semanas
```

#### 8.4 Hitos y criterios de aceptación

| Hito | Fin Mes | Criterio de aceptación |
|---|---|---|
| Prototipo validado en lab | 3 | Detección ≥95%, 0 falsos positivos en 10 pruebas |
| 5 instalaciones completas | 5 | Fotografías, datos fluyendo a servidor, alerta funcional |
| Monitoreo sin fallos | 9 | Uptime >99%, ≥1 detección de daño reportada |
| Plan comercial aprobado | 12 | Board Universidad: OK para escalamiento |

---

## <a name="recursos"></a>9. RECURSOS REQUERIDOS

### Extensión: 2 páginas

### Estructura:

#### 9.1 Recursos humanos

| Rol | Dedicación | FTE | Responsabilidades |
|---|---|---|---|
| **Coordinador proyecto** (Joad Gaviria) | 100% × 12 meses | 1.0 | Dirección, firmware, hardware |
| **Ingeniero civil** (Maria Rubio) | 50% × 12 meses | 0.5 | Caracterización edificios, reportes |
| **Desarrollador backend** (Daniel Paz) | 60% × 12 meses | 0.6 | Plataforma SaaS, base de datos |
| **Técnico instalación** | 100% × 4 meses | 0.33 | Montaje físico en 5 edificios |
| **Asesor comercial** (externo) | 10% × 3 meses | 0.025 | Validación modelo negocio |
| **Gestor administrativo** (UC) | 20% × 12 meses | 0.17 | Contabilidad, reportes, permisos |

**Total FTE:** 2.63 años-persona

#### 9.2 Recursos técnicos y equipamiento

| Item | Cantidad | Costo unitario | Total | Justificación |
|---|---|---|---|---|
| **Hardware** | | | |  |
| Acelerómetro LIS3DH | 20 | USD 8 | USD 160 | 5 edificios × 3 unidades (backup) |
| Microcontrolador STM32H723VGT6 | 20 | USD 12 | USD 240 | Ídem |
| Batería 3.7V 5000 mAh | 25 | USD 5 | USD 125 | Recambios |
| Tarjeta Micro SD 32GB | 10 | USD 4 | USD 40 | Almacenamiento local |
| Modem 4G LTE | 5 | USD 30 | USD 150 | Comunicación |
| Carcasas, pernos, cables | - | - | USD 200 | Montaje |
| **Laboratorio** | | | |  |
| Acelerador sísmico (rental) | 1 | USD 500/mes | USD 1,500 | 3 meses validación |
| Banco de vibración | 1 | USD 100/mes | USD 300 | Ídem |
| **Infraestructura software** | | | |  |
| Servidor AWS (12 meses) | 1 | USD 100/mes | USD 1,200 | T3.small, BD PostgreSQL |
| Certificado SSL | 1 | USD 50/año | USD 50 | Seguridad |
| Herramientas dev (Git, CI/CD) | 1 | USD 0 | USD 0 | Open source (GitHub) |
| **Capacitación** | | | |  |
| Aula/materiales talleres | 2 | USD 200 | USD 400 | 20 personas × 2 jornadas |

**Subtotal Recursos:** ~USD 4,500 (~COP 18 millones)

#### 9.3 Infraestructura disponible (en la Universidad del Cauca)

```
✓ Laboratorio SHM UC: espacio, equipamiento básico
✓ Taller de electrónica: herramientas de soldadura, osciloscopio
✓ Servidor académico: capacidad para base datos histórica
✓ Acceso a licencias de software: Matlab (validación algoritmos)
✓ Biblioteca: acceso a papers IEEE, normas técnicas
```

---

## <a name="presupuesto"></a>10. PRESUPUESTO

### Extensión: 2–3 páginas

**Función:** Justificar cada peso y demostrar eficiencia.

### Estructura:

#### 10.1 Resumen presupuestario general

```
                                    MONTO (COP)
Salarios y personal                 $ 120,000,000
Hardware y equipamiento             $  18,000,000
Infraestructura TI (servidores)     $   8,000,000
Viajes y logística                  $   6,000,000
Capacitación y eventos              $   3,000,000
Materiales y suministros            $   2,000,000
Contingencia (10%)                  $  15,700,000
                                    ─────────────
TOTAL PROYECTO                      $ 172,700,000
                                    ═════════════

Duración:       12 meses
Costo mensual promedio: $ 14,391,667
Costo por edificio:     $ 34,540,000 (hardware + instalación)
```

#### 10.2 Desglose detallado por capítulo

**CAPÍTULO 1: PERSONAL (COP $120M)**

| Rol | Salario mensual | Meses | Total |
|---|---|---|---|
| Coordinador técnico (1.0 FTE) | $ 3,500,000 | 12 | $ 42,000,000 |
| Ingeniero civil (0.5 FTE) | $ 2,000,000 | 12 | $ 24,000,000 |
| Desarrollador backend (0.6 FTE) | $ 2,500,000 | 12 | $ 30,000,000 |
| Técnico instalación (0.33 FTE) | $ 1,500,000 | 4 | $ 6,000,000 |
| Gestor administrativo (0.17 FTE) | $ 1,200,000 | 12 | $ 2,040,000 |
| Asesor comercial (externo) | $ 3,000,000 | 0.1 | $ 300,000 |
| **Subtotal** | | | **$ 104,340,000** |
| Beneficios sociales (15%) | | | **$ 15,651,000** |
| **TOTAL PERSONAL** | | | **$ 120,001,000** |

**CAPÍTULO 2: HARDWARE Y EQUIPAMIENTO (COP $18M)**

| Item | Cantidad | V. unitario | Total |
|---|---|---|---|
| Acelerómetros LIS3DH | 20 | $ 32,000 | $ 640,000 |
| Microcontroladores STM32H7 | 20 | $ 48,000 | $ 960,000 |
| Baterías, SD, conectores | - | - | $ 800,000 |
| Cajas, herramientas montaje | - | - | $ 500,000 |
| Servidores y rack (rental) | 1 | $ 4,000,000 | $ 4,000,000 |
| Equipamiento laboratorio (rental) | - | - | $ 5,000,000 |
| Software licenciado (si aplica) | - | - | $ 3,200,000 |
| Impresoras y equipos audiovisuales | - | - | $ 2,900,000 |
| **TOTAL HARDWARE** | | | **$ 18,000,000** |

**CAPÍTULO 3: INFRAESTRUCTURA TI (COP $8M)**

| Concepto | Monto | Detalle |
|---|---|---|
| Servidor AWS/Azure (12 meses) | $ 4,800,000 | T3.small, almacenamiento 100GB |
| Certificado SSL + dominio | $ 400,000 | Seguridad HTTPS |
| Herramientas dev (licencias si no opensource) | $ 1,200,000 | Monitoreo, logging, CI/CD |
| Backups y redundancia | $ 1,200,000 | RTO/RPO <1 hora |
| Soporte técnico cloud | $ 400,000 | SLA 99.9% |
| **TOTAL TI** | | **$ 8,000,000** |

**CAPÍTULO 4: VIAJES Y LOGÍSTICA (COP $6M)**

| Concepto | Cantidad | V. unitario | Total |
|---|---|---|---|
| Desplazamientos Popayán (gasolina + viáticos) | 40 días | $ 120,000 | $ 4,800,000 |
| Transporte de equipos (especializado) | 5 viajes | $ 240,000 | $ 1,200,000 |
| **TOTAL LOGÍSTICA** | | | **$ 6,000,000** |

**CAPÍTULO 5: CAPACITACIÓN (COP $3M)**

| Concepto | Cantidad | Costo | Total |
|---|---|---|---|
| Talleres presenciales (2 jornadas × 20 técnicos) | 2 | $ 800,000 | $ 1,600,000 |
| Materiales capacitación (manuales impresos) | 50 | $ 20,000 | $ 1,000,000 |
| Plataforma e-learning (desarrollo) | 1 | $ 400,000 | $ 400,000 |
| **TOTAL CAPACITACIÓN** | | | **$ 3,000,000** |

**CAPÍTULO 6: MATERIALES Y SUMINISTROS (COP $2M)**

| Concepto | Monto |
|---|---|
| Papelería, tóner, consumibles | $ 800,000 |
| Empaque y envío de reportes | $ 600,000 |
| Seguros de equipos en campo | $ 600,000 |
| **TOTAL MATERIALES** | **$ 2,000,000** |

**CAPÍTULO 7: CONTINGENCIA (COP $15.7M)**

```
Contingencia al 10% sobre presupuesto base:
└─ Covers: cambios de alcance menores, eventos sísmicos 
   durante piloto, repotenciación de equipos, etc.
```

#### 10.3 Análisis de sensibilidad

```
ESCENARIO OPTIMISTA (-15% en costos):
├─ Hardware más barato (competencia de proveedores)
├─ Instalación más rápida (aprendizaje curva)
└─ Presupuesto final: ~$ 147M (ahorro 15%)

ESCENARIO PESIMISTA (+25% en costos):
├─ Cambios en requisitos de edificios
├─ Fallos en prototipo requieren rediseño
├─ Detraso de 2 meses → costos adicionales
└─ Presupuesto final: ~$ 216M

PUNTO DE EQUILIBRIO (Break-even):
Si modelo SaaS genera $ 50k/mes por edificio × 5 edificios:
  Ingresos: $ 3M/mes → 12 meses = $ 36M
  Menos costos operativos (year 2 onwards): $ 1.5M/mes
  ROI simple: (172.7M - 18M costo HW) / 34.7M = 4.5 años
  CON reinversión en nuevas instalaciones: 2–3 años
```

#### 10.4 Cofinanciación

```
FUENTES DE FINANCIAMIENTO:

1. Universidad del Cauca
   └─ Infraestructura (laboratorios, personal académico): ~$ 30M estimado
   
2. Alcaldía Popayán
   └─ Acceso a edificios, equipamiento municipal: ~$ 10M
   
3. Solicitante (este proyecto)
   └─ Inversión en I+D + implementación: $ 172.7M

TOTAL COFINANCIACIÓN: ~$ 212.7M
```

---

## <a name="riesgos"></a>11. ANÁLISIS DE RIESGOS

### Extensión: 2 páginas

### Estructura:

#### 11.1 Matriz de riesgos

| # | Riesgo | Probabilidad | Impacto | Severidad | Estrategia de mitigación |
|---|---|---|---|---|---|
| **R1** | Falso positivo en detección (alerta innecesaria) | Media (40%) | Medio (cost réputation) | MEDIO | Votación de picos (ya implementado), umbral calibrado, validación de 3 ciclos antes de alerta |
| **R2** | Daño estructural real NO detectado | Baja (10%) | Alto (colapso potencial) | ALTO | Validación doble con inspector visual, margen de seguridad en DI, revisión anual |
| **R3** | Pérdida de datos por fallo de servidor | Baja (5%) | Medio | BAJO | Backup automático diario, redundancia RDS, historial local en SD |
| **R4** | Sensor desacoplado (vibración → mala lectura) | Media (30%) | Medio | MEDIO | Sensor de acoplamiento, alarma de validación, reinspección trimestral |
| **R5** | Rechazo de Alcaldía a instalación en edificios | Baja (15%) | Alto (project dead) | MEDIO-ALTO | Acuerdo firmado mes 2, endorso de Ministerio Cultura, demostración en edificio piloto |
| **R6** | Retraso en obtención de permisos/convenios | Media (35%) | Medio (timeline +2m) | MEDIO | Gestión temprana (mes 1), respaldo de rectoría UC, contactos previos con Alcaldía |
| **R7** | Evento sísmico real durante piloto | Muy baja (3%) | Muy alto (invalida piloto) | BAJO (pero crítico) | Protocolo de excitación controlada en lab, interpretación cuidadosa de datos |
| **R8** | Presupuesto insuficiente | Media (25%) | Medio (cortes en scope) | MEDIO | Contingencia 10%, presupuestos base validados, opciones de reducción claras |
| **R9** | Defección de personal clave | Baja (10%) | Alto (pérdida conocimiento) | MEDIO | Documentación exhaustiva, replicas entrenadas, contratos de exclusividad |
| **R10** | Competencia comercial (startup externa) | Media (40%) | Bajo (market share) | BAJO | First-mover advantage, patente pendiente, relación con gobiernos |

#### 11.2 Descripción de riesgos prioritarios

**RIESGO 5: Rechazo de Alcaldía a instalación (PROBABILIDAD MEDIA, IMPACTO ALTO)**

```
CAUSA RAÍZ:
- Cambio de administración municipal → nuevas prioridades
- Preocupación por responsabilidad legal si sistema no detecta daño
- Falta de presupuesto en 2026

ESTRATEGIAS DE MITIGACIÓN:
1. Acuerdo escrito firmado ANTES de iniciar (mes 1–2)
   └─ Clausula: "Validación técnica de UC + co-responsabilidad"
2. Endorso de Ministerio de Cultura
   └─ Escribir a MinCultura en propuesta: pedir carta de respaldo
3. Demostración en edificio piloto de bajo riesgo
   └─ Ej: edificio municipal vacío, no crítico
4. Contingencia: ampliar a otros municipios (Ipiales, Silvia)
   └─ Validar demanda en mes 2–3

INDICADORES DE ALERTA:
- Alcaldía no responde en 2 semanas
- Cambio de secretario de obras/planeación
- Presupuesto municipal público: recortes en cultura
```

**RIESGO 1: Falso positivo en detección (PROBABILIDAD MEDIA, IMPACTO MEDIO)**

```
CAUSA RAÍZ:
- Umbral SHM_UMBRAL_PICO puede ser demasiado bajo
- Cambios ambientales (temperatura, humedad) → cambios frecuencia
- Resonancia por viento, tráfico (no daño)

ESTRATEGIAS DE MITIGACIÓN:
1. Ya implementadas:
   ├─ Votación de picos en calibración (≥3 de 5 ciclos)
   ├─ Umbral ajustado a 2× noise floor
   ├─ Flag post_evento para descartar buffers contaminados
   └─ Timeout de 3 ciclos antes de generar alerta

2. Adicionales durante piloto:
   ├─ Registro de eventos climatológicos
   ├─ Comparación de DI antes/después de lluvia, viento
   ├─ Validación visual cada alerta (inspector semanal)
   └─ Machine learning posterior: filtrar falsos positivos

INDICADORES DE ALERTA:
- >5 alertas sin daño visible en 2 semanas
- Correlación con eventos climáticos >70%
```

#### 11.3 Plan de contingencia

```
SI el prototipo no pasa validación técnica (end month 3):
├─ Opción A: Rediseño de algoritmo FFT (1 mes adicional)
├─ Opción B: Cambiar a marca diferente de acelerómetro (ADXL355)
└─ Opción C: Escalar a universidad partner (si UC no puede continuar)

SI Alcaldía rechaza instalación:
├─ Opción A: Implementar en edificio privado (museo, iglesia)
├─ Opción B: Expandir a municipios adyacentes
└─ Opción C: Hacer piloto académico puro (no comercial)

SI hay retraso de 3+ meses:
├─ Reducir número de edificios a 3 (mantener calidad)
├─ Extender duración a 18 meses
└─ Reasignar presupuesto a R&D (menos implementación)
```

---

## <a name="indicadores"></a>12. INDICADORES Y EVALUACIÓN

### Extensión: 2 páginas

### Estructura:

#### 12.1 Indicadores clave de desempeño (KPI)

| KPI | Meta | Línea base | Frecuencia | Responsable |
|---|---|---|---|---|
| **Validación técnica** | | | | |
| Tasa de detección correcta | ≥95% | 0% | End month 3 | Joad |
| Falsos positivos | <5% | 0% | End month 3 | Joad |
| Resolución espectral | ±0.5% en freq | N/A | Continuous | Joad |
| **Implementación** | | | | |
| Instalaciones completadas | 5 de 5 | 0 | End month 5 | Maria |
| Uptime del sistema | >99% | 0% | Monthly | Daniel |
| Tiempo de resolución incidencias | <24h | N/A | Per incident | Daniel |
| **Capacitación** | | | | |
| Técnicos certificados | 20 | 0 | End month 9 | Maria |
| Satisfacción capacitación | ≥4/5 | N/A | Post taller | Maria |
| **Comercial** | | | | |
| Demanda validada | ≥3 municipios | 0 | End month 12 | Asesor |
| Costo por instalación | <USD 300 | ~USD 400 | End month 12 | Joad |
| Plan financiero | 3 años proyectado | N/A | End month 12 | Gestor |

#### 12.2 Indicadores de impacto

| Dimensión | Indicador | Meta | Medir cómo |
|---|---|---|---|
| **Social** | Reducción tiempo detección daño | De 2–3 años a <3 meses | Comparación: casos históricos vs. piloto |
| **Social** | Población con mejor seguridad | 5,000+ habitantes | Encuesta beneficiarios (mes 11) |
| **Económico** | Ahorro por prevención | $2–5M/año en 5 edificios | Comparación costo reparación preventiva vs. curativa |
| **Ambiental** | Demoliciones evitadas | ≥1 edificio | Evitar colapso = preservación patrimonio |
| **Científico** | Publicaciones en peer-review | ≥2 artículos | IEEE, journal SHM o similar |
| **Comercial** | Escalamiento validado | 20+ edificios en 3 años | Pipeline de órdenes, LOI (letter of intent) |

#### 12.3 Sistema de seguimiento y evaluación

```
FRECUENCIA DE REPORTE:

├─ Semanal (interno equipo)
│  └─ Stand-up meeting: avances, bloqueos, desvíos
│
├─ Quincenal (sponsor + coordinador)
│  └─ Dashboard: KPI status, issues log, presupuesto ejecutado
│
├─ Mensual (gobierno + Alcaldía)
│  └─ Reporte formal: hitos, entregables, riesgos actualizados
│
└─ Trimestral (junta de dirección + evaluadores externos)
   └─ Revisión crítica: desempeño vs. plan, decisiones de continuidad

HERRAMIENTAS:

- Jira/Asana: gestión de tareas
- Tableau/PowerBI: visualización KPI
- GitHub: versionamiento código
- Google Sheets: presupuesto en tiempo real
```

#### 12.4 Evaluación externa

```
EVALUADOR EXTERNO (mes 6, 9, 12):
├─ Ingeniero especialista SHM de otra universidad
├─ Valida metodología, resultados, calidad técnica
├─ Produce reporte independiente
└─ Recomendaciones de continuidad / escalamiento

AUDITORÍA FINANCIERA (mes 12):
├─ Contador externo valida ejecución presupuestaria
├─ Verifica cumplimiento de adquisiciones públicas
├─ Emite dictamen
└─ Aval para nuevas fases de financiamiento
```

---

## <a name="impacto"></a>13. IMPACTO ESPERADO

### Extensión: 2 páginas

### Estructura:

#### 13.1 Impacto a corto plazo (0–6 meses)

```
TÉCNICO:
✓ Prototipo validado y documentado
✓ Algoritmos optimizados para bajo consumo
✓ Primera base de datos histórica de vibraciones de Popayán

INSTITUCIONAL:
✓ Visibilidad de UC en medios (lanzamiento piloto)
✓ Conexión con actores territoriales (Alcaldía, MinCultura)
✓ Posicionamiento como expertos en patrimonio + innovación

MERCADO:
✓ Cartera de prospectos potenciales identificada
✓ Validación de demanda (encuestas, cartas de interés)
✓ MVP (Minimum Viable Product) listo para comercializar
```

#### 13.2 Impacto a mediano plazo (6–18 meses)

```
ESTRUCTURAL:
✓ 5 edificios patrimoniales con monitoreo continuo
✓ Primeras detecciones de daño temprano (esperable >1 edificio)
✓ Costos de reparación preventiva evitados: $2–5M COP
✓ Vida útil de edificios extendida

TÉCNICO:
✓ Base de datos de 12 meses de vibraciones
✓ Machine learning aplicado: reducción de falsos positivos
✓ Versión mejorada del software (v2.0+)

ECONÓMICO:
✓ Ingresos SaaS: $3M/mes × 12 = $36M año 2 en piloto
✓ Spin-off comercial en proceso (estructura legal)
✓ Empleos generados: instaladores, técnicos (10+ personas)

ACADÉMICO:
✓ 2–3 publicaciones en revistas indexadas
✓ Tesis de maestría completadas (estudiantes coequiperos)
✓ Reconocimiento en comunidad SHM internacional
```

#### 13.3 Impacto a largo plazo (18+ meses, escalamiento)

```
TERRITORIAL:
✓ 20–50 edificios monitoreados en Cauca
✓ Red de ciudades vigiladas: Popayán, Ipiales, Silvia
✓ Base de datos regional: comparación de comportamientos dinámicos

ECONÓMICO:
✓ Empresa spin-off formada y operativa
✓ Ingresos recurrentes: $30–50M/año por SaaS
✓ Potencial expansión nacional: 200+ instalaciones
✓ Modelos de financiamiento: crédito a municipios via BID, CAF

SOCIAL:
✓ Reducción de muertes por colapso estructural
✓ Millones COP ahorrados en reparaciones innecesarias
✓ 100+ familias en patrimonio con seguridad mejorada

AMBIENTAL:
✓ Preservación activa del patrimonio (sin demoliciones)
✓ Reducción de emisiones CO2 (menos construcción = menos cemento)

POLÍTICO:
✓ Modelo de innovación pública replicable
✓ Caso de éxito en transferencia universidad → territorio
✓ Potencial política nacional (MinCiencias, MinCultura)
```

---

## <a name="sostenibilidad"></a>14. SOSTENIBILIDAD DEL PROYECTO

### Extensión: 1–2 páginas

### Estructura:

#### 14.1 Sostenibilidad financiera

```
MODELO 1: SaaS DE SUSCRIPCIÓN (Recomendado)

Ingresos por edificio:
├─ Hardware inicial: USD 300 (one-time)
├─ Instalación: USD 200 (one-time)
├─ SaaS mensual: USD 50–100 (recurrente)
└─ ROI: 12–18 meses

Escenario 5 edificios:
├─ Año 1 (piloto): ingresos hardware = USD 2,500
├─ Año 2: ingresos SaaS = USD 30,000–60,000/año
├─ Año 3+: ingresos combinados + nuevas instalaciones

MODELO 2: VENTA DE EQUIPOS + CONSULTORÍA

├─ Venta de sistema completo: USD 3,000–5,000 por edificio
├─ Consultoría de análisis: USD 1,000–2,000 por análisis
├─ Mantenimiento: USD 500/año por edificio
└─ Margen: 40–50%

MODELO HÍBRIDO (Propuesto):
├─ Gobiernos municipales: SaaS (bajo CAPEX)
└─ Sector privado (hoteles, museos): venta equipos
```

#### 14.2 Sostenibilidad técnica

```
DESPUÉS DEL PROYECTO (año 2+):

1. Transición a Alcaldía
   └─ UC transfiere operación diaria a personal municipal capacitado
   └─ UC mantiene soporte técnico (contrato): 10h/mes
   └─ Costo Alcaldía: ~$2M/año (1 FTE técnico + servidor)

2. Actualización de equipos
   └─ Baterías: reemplazo cada 2 años (~$50k por edificio)
   └─ Firmware: actualizaciones semestrales (open source)
   └─ Servidor: escalamiento con demanda (cloud elasticidad)

3. Continuidad académica
   └─ Laboratorio SHM UC se especializa en patrimonio
   └─ Investigación continua (nuevos estudiantes cada año)
   └─ Contribuciones a software abierto (GitHub)
```

#### 14.3 Sostenibilidad institucional

```
COMPROMISO UNIVERSIDAD DEL CAUCA:

✓ Laboratorio SHM como unidad permanente (2024+)
✓ Línea de investigación en patrimonio + IoT (estatuto académico)
✓ Presupuesto anual: $5–10M para mantenimiento + innovación
✓ Acuerdos de cofinanciación con Alcaldía (convenio 2026–2028)

ANCLA TERRITORIAL:
✓ Alcaldía asume costos operativos año 2 en adelante
✓ Presupuesto patrimonio = partida anual +10% para monitoreo
✓ Política pública local: "Patrimonio inteligente" (documento 2027)
```

#### 14.4 Indicadores de sostenibilidad

| Indicador | Target | Cómo validar |
|---|---|---|
| Ingresos SaaS año 2 | >$30M | Contabilidad empresa |
| Uptime sistema | >99% | Monitoreo continuo |
| Satisfacción usuarios | ≥4/5 | NPS survey anual |
| Retención clientes | >90% | Tasa de renovación |
| Equipo permanente UC | ≥2 FTE | Contratación formal |
| Capacidad local | 20+ técnicos | Certificaciones emitidas |

---

## <a name="anexos"></a>15. ANEXOS

```
A. DOCUMENTOS TÉCNICOS
   ├─ Ficha técnica Acelerómetro LIS3DH
   ├─ Datasheet Microcontrolador STM32H723VGT6
   ├─ Arquitectura de firmware (diagramas)
   ├─ Esquema de conexiones (KiCAD / PDF)
   ├─ Planos de PCB prototipo
   ├─ Código fuente (GitHub link + documentación)
   └─ Reporte de validación técnica (ISO 13822)

B. DOCUMENTACIÓN LEGAL
   ├─ Convenio Alcaldía Popayán (borrador)
   ├─ Acuerdo de confidencialidad
   ├─ Política de privacidad de datos
   ├─ Términos de servicio SaaS
   └─ Solicitud de soporte MinCultura (borrador)

C. EVIDENCIA ACADÉMICA
   ├─ CV de ejecutores (Joad, Maria, Daniel)
   ├─ Cartas de respaldo (Rector UC, Decano Ingeniería)
   ├─ Publicaciones previas del equipo (SHM, IoT)
   ├─ Premios / reconocimientos relevantes
   └─ Fotografías del prototipo funcional

D. ANÁLISIS COMERCIAL
   ├─ Business Model Canvas
   ├─ Análisis de competencia (tabla comparativa)
   ├─ Proyecciones financieras (5 años)
   ├─ Cartas de interés de municipios
   └─ Plan de marketing / posicionamiento

E. REFERENCIAS NORMATIVAS
   ├─ Copia Decreto 763/2009
   ├─ Extracto Plan Desarrollo Cauca 2020-2023
   ├─ ODS relacionados (imprimibles)
   └─ Normas técnicas: ISO 13822, IEEE C37.41, etc.

F. FOTOGRAFÍAS Y VISUALES
   ├─ Fotos del prototipo en funcionamiento
   ├─ Fotos de edificios patrimoniales en Popayán
   ├─ Renders de instalación en edificio
   ├─ Dashboard SaaS (screenshots)
   └─ Infografía de impacto (1 página)

G. CARTA DE PRESENTACIÓN
   └─ Breve presentación del equipo + proyecto (1 página)
```

---

---

# PARTE 2: GUÍA DETALLADA POR SECCIÓN

*(Esta sección se completará en el siguiente documento)*

---

**Fin del documento PLANTILLA MASTER**

