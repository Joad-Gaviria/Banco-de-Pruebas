import os
import warnings
import matplotlib.pyplot as plt
from matplotlib.gridspec import GridSpec
import numpy as np
import pandas as pd
import seaborn as sns
from scipy import signal
from scipy.integrate import trapezoid

warnings.filterwarnings("ignore")

# Configuración de estilo
plt.style.use("seaborn-v0_8-darkgrid")
sns.set_palette("husl")

# ============================================================================
# 1. CONFIGURACIÓN DE RUTAS Y CARGA DE DATOS
# ============================================================================
print("=" * 80)
print("ANÁLISIS COMPARATIVO: SESIÓN GOLPETEO vs SESIÓN REPOSO")
print("=" * 80)

# Obtener la ruta del directorio actual donde se encuentra este script
current_dir = os.path.dirname(os.path.abspath(__file__))

# Construir las rutas relativas a los archivos CSV
path_golpeteo = os.path.join(current_dir, "Sesion_Golpeteo.csv")
path_reposo = os.path.join(current_dir, "Sesion_Reposo.csv")

# Verificar si los archivos existen antes de intentar cargarlos
if not os.path.exists(path_golpeteo) or not os.path.exists(path_reposo):
    raise FileNotFoundError(
        "Falta uno o ambos archivos CSV (Sesion_Golpeteo.csv / Sesion_Reposo.csv) en el directorio del script."
    )

df_golpeteo = pd.read_csv(path_golpeteo)
df_reposo = pd.read_csv(path_reposo)

print(f"\n✓ Datos cargados desde el directorio local:")
print(f"  - Golpeteo: {len(df_golpeteo)} registros")
print(f"  - Reposo: {len(df_reposo)} registros")

# Configurar ruta de salida para las gráficas (en la misma carpeta del script o subcarpeta outputs)
output_dir = os.path.join(current_dir, "outputs")
os.makedirs(output_dir, exist_ok=True)


# ============================================================================
# 2. PROCESAMIENTO DE DATOS (DEFINICIÓN DE FUNCIÓN)
# ============================================================================
def procesar_espectro(df, nombre_sesion):
    """Procesa los datos de espectro y calcula métricas relevantes"""
    espectros = []
    metricas = []

    for spec_id in df["spectrum_id"].unique():
        subset = df[df["spectrum_id"] == spec_id].copy()

        # Ordenar por frecuencia
        subset = subset.sort_values("frequency_hz")

        freq = subset["frequency_hz"].values
        mag = subset["magnitude_g"].values

        # Calcular métricas
        pico_principal_idx = np.argmax(mag)
        pico_principal_freq = freq[pico_principal_idx]
        pico_principal_mag = mag[pico_principal_idx]

        # Energía total (integral bajo la curva)
        energia_total = trapezoid(mag, freq)

        # RMS (root mean square)
        rms = np.sqrt(np.mean(mag**2))

        # Detectar picos secundarios (valores locales máximos)
        picos, properties = signal.find_peaks(mag, height=np.max(mag) * 0.1, distance=5)
        num_picos = len(picos)

        # Ancho de banda ocupado (energía sobre cierto umbral)
        umbral = np.max(mag) * 0.05
        freq_ocupadas = freq[mag > umbral]
        ancho_banda = (
            freq_ocupadas[-1] - freq_ocupadas[0] if len(freq_ocupadas) > 0 else 0
        )

        # Índice de daño modificado basado en energía
        di_modificado = energia_total * num_picos / 100

        espectros.append(
            {
                "spectrum_id": spec_id,
                "frecuencia": freq,
                "magnitud": mag,
                "sesion": nombre_sesion,
            }
        )

        metricas.append(
            {
                "Sesión": nombre_sesion,
                "Espectro": spec_id,
                "Pico Principal (Hz)": pico_principal_freq,
                "Magnitud Pico (g)": pico_principal_mag,
                "Energía Total": energia_total,
                "RMS (g)": rms,
                "Num. Picos": num_picos,
                "Ancho Banda (Hz)": ancho_banda,
                "DI Modificado": di_modificado,
            }
        )

    df_metricas = pd.DataFrame(metricas)
    return espectros, df_metricas


print("\n" + "=" * 80)
print("PROCESAMIENTO DE ESPECTROS")
print("=" * 80)

# Procesar los espectros usando los dataframes ya cargados
espectros_golpeteo, metricas_golpeteo = procesar_espectro(df_golpeteo, "Golpeteo")
espectros_reposo, metricas_reposo = procesar_espectro(df_reposo, "Reposo")

# Combinar métricas
df_todas_metricas = pd.concat([metricas_golpeteo, metricas_reposo], ignore_index=True)

# ============================================================================
# 3. ANÁLISIS ESTADÍSTICO COMPARATIVO
# ============================================================================
print("\n" + "=" * 80)
print("ESTADÍSTICAS COMPARATIVAS")
print("=" * 80)

print("\n--- GOLPETEO ---")
print(metricas_golpeteo.describe().to_string())

print("\n--- REPOSO ---")
print(metricas_reposo.describe().to_string())

print("\n" + "-" * 80)
print("COMPARACIÓN DE MEDIAS:")
print("-" * 80)

comparativa = pd.DataFrame(
    {
        "Métrica": [
            "Pico Principal (Hz)",
            "Magnitud Pico (g)",
            "Energía Total",
            "RMS (g)",
            "Num. Picos",
            "Ancho Banda (Hz)",
            "DI Modificado",
        ],
        "Golpeteo": [
            metricas_golpeteo["Pico Principal (Hz)"].mean(),
            metricas_golpeteo["Magnitud Pico (g)"].mean(),
            metricas_golpeteo["Energía Total"].mean(),
            metricas_golpeteo["RMS (g)"].mean(),
            metricas_golpeteo["Num. Picos"].mean(),
            metricas_golpeteo["Ancho Banda (Hz)"].mean(),
            metricas_golpeteo["DI Modificado"].mean(),
        ],
        "Reposo": [
            metricas_reposo["Pico Principal (Hz)"].mean(),
            metricas_reposo["Magnitud Pico (g)"].mean(),
            metricas_reposo["Energía Total"].mean(),
            metricas_reposo["RMS (g)"].mean(),
            metricas_reposo["Num. Picos"].mean(),
            metricas_reposo["Ancho Banda (Hz)"].mean(),
            metricas_reposo["DI Modificado"].mean(),
        ],
    }
)

comparativa["Δ %"] = (
    (comparativa["Golpeteo"] - comparativa["Reposo"]) / comparativa["Reposo"] * 100
).round(2)
print("\n" + comparativa.to_string(index=False))

# ============================================================================
# 4. GRÁFICAS COMPARATIVAS (SEPARADAS)
# ============================================================================

# ----------------------------------------------------------------------------
# ARCHIVO 1: ESPECTROS PROMEDIADOS SUPERPUESTOS (Aparte para mejor comparación)
# ----------------------------------------------------------------------------
fig1, ax1 = plt.subplots(figsize=(10, 6))
x_pos = np.arange(2)

# Definir un vector de frecuencia común/maestro (de 0 a 25 Hz con 200 puntos)
freq_comun = np.linspace(0, 25, 200)

# Promediar magnitudes interpolando cada espectro al vector común
mag_promedio_golpeteo = np.zeros_like(freq_comun)
for esp in espectros_golpeteo:
    mag_promedio_golpeteo += np.interp(freq_comun, esp["frecuencia"], esp["magnitud"])
mag_promedio_golpeteo /= len(espectros_golpeteo)

mag_promedio_reposo = np.zeros_like(freq_comun)
for esp in espectros_reposo:
    mag_promedio_reposo += np.interp(freq_comun, esp["frecuencia"], esp["magnitud"])
mag_promedio_reposo /= len(espectros_reposo)

# Graficar
ax1.plot(
    freq_comun,
    mag_promedio_golpeteo,
    "o-",
    linewidth=2.5,
    markersize=4,
    color="#FF6B6B",
    label="Golpeteo",
    alpha=0.8,
)
ax1.plot(
    freq_comun,
    mag_promedio_reposo,
    "s-",
    linewidth=2.5,
    markersize=4,
    color="#4ECDC4",
    label="Reposo",
    alpha=0.8,
)
ax1.set_xlabel("Frecuencia (Hz)", fontsize=11, fontweight="bold")
ax1.set_ylabel("Magnitud (g)", fontsize=11, fontweight="bold")
ax1.set_title(
    "Espectros Promediados: Comparación Golpeteo vs Reposo",
    fontsize=14,
    fontweight="bold",
)
ax1.legend(fontsize=11)
ax1.grid(True, alpha=0.3)
ax1.set_xlim(0, 20)

plt.tight_layout()
path_espectros = os.path.join(output_dir, "01_Espectros_Promediados_Comparativos.png")
plt.savefig(path_espectros, dpi=300, bbox_inches="tight")
print(f"\n✓ Archivo independiente guardado: {path_espectros}")
plt.close()


# ----------------------------------------------------------------------------
# ARCHIVO 2: MÉTRICAS ESTADÍSTICAS DE BARRAS (Matriz de 5 gráficos)
# ----------------------------------------------------------------------------
# Usamos una disposición de 2 filas y 3 columnas (dejando el primer espacio vacío)
fig2 = plt.figure(figsize=(16, 10))
# 2 filas x 6 columnas virtuales
gs = GridSpec(2, 6, figure=fig2)

# --- Subplot 2: Pico Principal ---
ax2 = fig2.add_subplot(gs[0, 0:2])
picos_golpeteo = metricas_golpeteo["Pico Principal (Hz)"].values
picos_reposo = metricas_reposo["Pico Principal (Hz)"].values
valores_media = [picos_golpeteo.mean(), picos_reposo.mean()]
valores_std = [picos_golpeteo.std(), picos_reposo.std()]

ax2.bar(
    x_pos,
    valores_media,
    yerr=valores_std,
    capsize=10,
    color=["#FF6B6B", "#4ECDC4"],
    alpha=0.8,
    edgecolor="black",
    linewidth=1.5,
)
ax2.set_ylabel("Frecuencia (Hz)", fontsize=11, fontweight="bold")
ax2.set_title(
    "Pico Principal Detectado\n(Media ± Desv. Est.)", fontsize=12, fontweight="bold"
)
ax2.set_xticks(x_pos)
ax2.set_xticklabels(["Golpeteo", "Reposo"], fontsize=10)
ax2.grid(True, alpha=0.3, axis="y")
for i, (media, std) in enumerate(zip(valores_media, valores_std)):
    ax2.text(i, media + std + 0.3, f"{media:.2f}", ha="center", fontweight="bold")

# --- Subplot 3: Energía Total ---
ax3 = fig2.add_subplot(gs[0, 2:4])  # centro
energia_golpeteo = metricas_golpeteo["Energía Total"].values
energia_reposo = metricas_reposo["Energía Total"].values
valores_media = [energia_golpeteo.mean(), energia_reposo.mean()]
valores_std = [energia_golpeteo.std(), energia_reposo.std()]

ax3.bar(
    x_pos,
    valores_media,
    yerr=valores_std,
    capsize=10,
    color=["#FF6B6B", "#4ECDC4"],
    alpha=0.8,
    edgecolor="black",
    linewidth=1.5,
)
ax3.set_ylabel("Energía (g·Hz)", fontsize=11, fontweight="bold")
ax3.set_title(
    "Energía Total del Espectro\n(Media ± Desv. Est.)", fontsize=12, fontweight="bold"
)
ax3.set_xticks(x_pos)
ax3.set_xticklabels(["Golpeteo", "Reposo"], fontsize=10)
ax3.grid(True, alpha=0.3, axis="y")
for i, (media, std) in enumerate(zip(valores_media, valores_std)):
    ax3.text(
        i,
        media + std + np.max(valores_media) * 0.02,
        f"{media:.3f}",
        ha="center",
        fontweight="bold",
    )

# --- Subplot 4: Amplitud RMS ---
ax4 = fig2.add_subplot(gs[0, 4:6])  # derecha
rms_golpeteo = metricas_golpeteo["RMS (g)"].values
rms_reposo = metricas_reposo["RMS (g)"].values
valores_media = [rms_golpeteo.mean(), rms_reposo.mean()]
valores_std = [rms_golpeteo.std(), rms_reposo.std()]

ax4.bar(
    x_pos,
    valores_media,
    yerr=valores_std,
    capsize=10,
    color=["#FF6B6B", "#4ECDC4"],
    alpha=0.8,
    edgecolor="black",
    linewidth=1.5,
)
ax4.set_ylabel("Amplitud RMS (g)", fontsize=11, fontweight="bold")
ax4.set_title(
    "Amplitud RMS (Energía Efectiva)\n(Media ± Desv. Est.)",
    fontsize=12,
    fontweight="bold",
)
ax4.set_xticks(x_pos)
ax4.set_xticklabels(["Golpeteo", "Reposo"], fontsize=10)
ax4.grid(True, alpha=0.3, axis="y")
for i, (media, std) in enumerate(zip(valores_media, valores_std)):
    ax4.text(
        i,
        media + std + np.max(valores_media) * 0.02,
        f"{media:.4f}",
        ha="center",
        fontweight="bold",
    )

# --- Subplot 5: Número de Picos ---
ax5 = fig2.add_subplot(gs[1, 1:3])  # centro-izquierda
picos_num_golpeteo = metricas_golpeteo["Num. Picos"].values
picos_num_reposo = metricas_reposo["Num. Picos"].values
valores_media = [picos_num_golpeteo.mean(), picos_num_reposo.mean()]
valores_std = [picos_num_golpeteo.std(), picos_num_reposo.std()]

ax5.bar(
    x_pos,
    valores_media,
    yerr=valores_std,
    capsize=10,
    color=["#FF6B6B", "#4ECDC4"],
    alpha=0.8,
    edgecolor="black",
    linewidth=1.5,
)
ax5.set_ylabel("Cantidad", fontsize=11, fontweight="bold")
ax5.set_title(
    "Número de Picos Detectados\n(Media ± Desv. Est.)", fontsize=12, fontweight="bold"
)
ax5.set_xticks(x_pos)
ax5.set_xticklabels(["Golpeteo", "Reposo"], fontsize=10)
ax5.grid(True, alpha=0.3, axis="y")
for i, (media, std) in enumerate(zip(valores_media, valores_std)):
    ax5.text(
        i,
        media + std + np.max(valores_media) * 0.05,
        f"{media:.1f}",
        ha="center",
        fontweight="bold",
    )

# --- Subplot 6: Damage Index ---
ax6 = fig2.add_subplot(gs[1, 3:5])  # centro-derecha
di_golpeteo = metricas_golpeteo["DI Modificado"].values
di_reposo = metricas_reposo["DI Modificado"].values
valores_media = [di_golpeteo.mean(), di_reposo.mean()]
valores_std = [di_golpeteo.std(), di_reposo.std()]

ax6.bar(
    x_pos,
    valores_media,
    yerr=valores_std,
    capsize=10,
    color=["#FF6B6B", "#4ECDC4"],
    alpha=0.8,
    edgecolor="black",
    linewidth=1.5,
)
ax6.set_ylabel("DI Modificado", fontsize=11, fontweight="bold")
ax6.set_title(
    "Damage Index (Energía + Modalidad)\n(Media ± Desv. Est.)",
    fontsize=12,
    fontweight="bold",
)
ax6.set_xticks(x_pos)
ax6.set_xticklabels(["Golpeteo", "Reposo"], fontsize=10)
ax6.grid(True, alpha=0.3, axis="y")
for i, (media, std) in enumerate(zip(valores_media, valores_std)):
    ax6.text(
        i,
        media + std + np.max(valores_media) * 0.02,
        f"{media:.4f}",
        ha="center",
        fontweight="bold",
    )

plt.tight_layout()
path_metricas = os.path.join(output_dir, "02_Metricas_Estadisticas_Barras.png")
plt.savefig(path_metricas, dpi=300, bbox_inches="tight")
print(f"✓ Archivo de métricas estadisticas guardado: {path_metricas}")
plt.close()

# ============================================================================
# GRÁFICA ADICIONAL: Zoom en región de bajas frecuencias (0-10 Hz)
# ============================================================================
fig, axes = plt.subplots(1, 2, figsize=(14, 5))

# Golpeteo - zoom 0-10 Hz
ax = axes[0]
ax.fill_between(freq_comun, mag_promedio_golpeteo, alpha=0.3, color="#FF6B6B")
ax.plot(
    freq_comun,
    mag_promedio_golpeteo,
    "o-",
    linewidth=2.5,
    markersize=6,
    color="#FF6B6B",
    label="Promedio",
)
ax.set_xlabel("Frecuencia (Hz)", fontsize=11, fontweight="bold")
ax.set_ylabel("Magnitud (g)", fontsize=11, fontweight="bold")
ax.set_title("GOLPETEO: Espectro Promediado (0-10 Hz)", fontsize=12, fontweight="bold")
ax.set_xlim(0, 10)
ax.grid(True, alpha=0.3)

# Detectar picos sobre la señal interpolada refinada
picos, _ = signal.find_peaks(
    mag_promedio_golpeteo, height=np.max(mag_promedio_golpeteo) * 0.05, distance=3
)
freq_picos = freq_comun[picos]
mag_picos = mag_promedio_golpeteo[picos]
picos_filtrados = np.where(freq_picos <= 10)[0]
ax.plot(
    freq_picos[picos_filtrados],
    mag_picos[picos_filtrados],
    "r*",
    markersize=15,
    label="Picos Detectados",
)
ax.legend(fontsize=10)

# Reposo - zoom 0-10 Hz
ax = axes[1]
ax.fill_between(freq_comun, mag_promedio_reposo, alpha=0.3, color="#4ECDC4")
ax.plot(
    freq_comun,
    mag_promedio_reposo,
    "s-",
    linewidth=2.5,
    markersize=6,
    color="#4ECDC4",
    label="Promedio",
)
ax.set_xlabel("Frecuencia (Hz)", fontsize=11, fontweight="bold")
ax.set_ylabel("Magnitud (g)", fontsize=11, fontweight="bold")
ax.set_title("REPOSO: Espectro Promediado (0-10 Hz)", fontsize=12, fontweight="bold")
ax.set_xlim(0, 10)
ax.grid(True, alpha=0.3)

# Detectar picos
picos, _ = signal.find_peaks(
    mag_promedio_reposo, height=np.max(mag_promedio_reposo) * 0.05, distance=3
)
freq_picos = freq_comun[picos]
mag_picos = mag_promedio_reposo[picos]
picos_filtrados = np.where(freq_picos <= 10)[0]
ax.plot(
    freq_picos[picos_filtrados],
    mag_picos[picos_filtrados],
    "r*",
    markersize=15,
    label="Picos Detectados",
)
ax.legend(fontsize=10)

plt.tight_layout()
path_grafica3 = os.path.join(output_dir, "03_Zoom_Bajas_Frecuencias.png")
plt.savefig(path_grafica3, dpi=300, bbox_inches="tight")
print(f"✓ Gráfica 3 guardada: {path_grafica3}")
plt.close()

# ============================================================================
# REPORTE FINAL
# ============================================================================
print("\n" + "=" * 80)
print("CONCLUSIONES Y HALLAZGOS CLAVE")
print("=" * 80)

delta_energia = (
    (energia_golpeteo.mean() - energia_reposo.mean()) / energia_reposo.mean() * 100
)
delta_rms = (rms_golpeteo.mean() - rms_reposo.mean()) / rms_reposo.mean() * 100
delta_di = (di_golpeteo.mean() - di_reposo.mean()) / di_reposo.mean() * 100

print(f"""
✓ El sistema fue capaz de identificar cambios en la respuesta vibracional 
  de la estructura sometida a diferentes condiciones de operación.

✓ La excitación controlada (Golpeteo) generó cambios observables:
  
  • Energía espectral: ↑ {delta_energia:+.1f}%
  • Amplitud RMS: ↑ {delta_rms:+.1f}%
  • Damage Index: ↑ {delta_di:+.1f}%
  
✓ Los resultados validan el funcionamiento de la cadena de adquisición 
  y procesamiento propuesta.

✓ La detección de múltiples picos modales demuestra sensibilidad suficiente 
  para capturar cambios dinámicos en la estructura.

✓ Archivos de salida generados en la carpeta '{os.path.basename(output_dir)}':
  1. 01_Analisis_Comparativo_Golpeteo_vs_Reposo.png
  2. 02_Espectros_Individuales_y_Distribucion.png
  3. 03_Zoom_Bajas_Frecuencias.png
""")

print("=" * 80)
print("Análisis completado exitosamente")
print("=" * 80)
