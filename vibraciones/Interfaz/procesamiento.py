"""Pestaña de procesamiento de señales para Atlas X.

Carga las aceleraciones guardadas por el visor (copia local) o por la microSD,
y ofrece herramientas de análisis espectral: FFT/Welch, detección de picos,
métricas, comparativa de sesiones, espectrograma y filtros.

El formato de entrada es el CSV de sesión:
    x_g,y_g,z_g,secuencia,t_ms,utc
También admite archivos sin cabecera (microSD) y líneas con el prefijo RAW,.
"""

import csv
from pathlib import Path

import numpy as np

import matplotlib

matplotlib.use("QtAgg")

from matplotlib.backends.backend_qtagg import FigureCanvasQTAgg as FigureCanvas
from matplotlib.figure import Figure

from scipy import signal

from PyQt6.QtCore import Qt
from PyQt6.QtWidgets import (
    QAbstractItemView,
    QCheckBox,
    QComboBox,
    QFileDialog,
    QFrame,
    QHBoxLayout,
    QLabel,
    QLineEdit,
    QListWidget,
    QMessageBox,
    QPushButton,
    QStackedWidget,
    QTableWidget,
    QTableWidgetItem,
    QVBoxLayout,
    QWidget,
)

# Paleta de Atlas X (coincide con Interfaz.py).
FONDO = "#101d2a"
SUPERFICIE = "#142637"
GRAFICA = "#112231"
LINEA = "#2a4255"
TEXTO = "#f3f0e7"
SECUNDARIO = "#a8bbc7"
ORO = "#e2bd7e"
MAGENTA = "#e879f9"
EJES_COLORES = {"X": "#82d4fa", "Y": "#f3c780", "Z": "#9de2bd", "Magnitud": MAGENTA}

VENTANAS = {
    "Hann": "hann",
    "Hamming": "hamming",
    "Blackman": "blackman",
    "Rectangular": "boxcar",
}

HERRAMIENTAS = (
    "FFT / Welch",
    "Detección de picos",
    "Métricas del espectro",
    "Comparativa de sesiones",
    "Espectrograma",
    "Filtros",
)


class Sesion:
    """Una sesión cargada: ejes y marcas de tiempo como arrays numpy."""

    def __init__(self, nombre, x, y, z, secuencia, t_ms, utc, fs):
        self.nombre = nombre
        self.x = np.asarray(x, dtype=float)
        self.y = np.asarray(y, dtype=float)
        self.z = np.asarray(z, dtype=float)
        self.secuencia = secuencia
        self.t_ms = t_ms
        self.utc = utc
        self.fs = fs

    def __len__(self):
        return len(self.x)


def _estimar_fs(t_ms):
    """Frecuencia de muestreo en Hz a partir del contador del STM32 (ms)."""
    if len(t_ms) > 1:
        diffs = np.diff(np.asarray(t_ms, dtype=float))
        diffs = np.where(diffs < 0, diffs + 2 ** 32, diffs)  # desbordamiento
        diffs = diffs[diffs > 0]
        if diffs.size:
            intervalo = float(np.median(diffs))
            if 0 < intervalo < 2000:
                return round(1000.0 / intervalo, 2)
    return 100.0


def cargar_csv(ruta):
    """Lee un CSV de sesión y devuelve un objeto :class:`Sesion`.

    Tolera cabecera opcional, campos ``utc`` vacíos y filas ``RAW,x,y,z``
    (firmware antiguo, sin secuencia ni reloj).
    """
    ruta = Path(ruta)
    x, y, z = [], [], []
    secuencia, t_ms, utc = [], [], []

    with open(ruta, "r", encoding="ascii", errors="replace") as archivo:
        for linea in archivo:
            linea = linea.strip()
            if not linea:
                continue
            if linea.startswith("RAW,"):
                linea = linea[4:]
            campos = linea.split(",")
            if len(campos) < 3:
                continue
            try:
                vx, vy, vz = float(campos[0]), float(campos[1]), float(campos[2])
            except ValueError:
                continue  # cabecera u otra línea no numérica

            x.append(vx)
            y.append(vy)
            z.append(vz)

            n = len(x)
            if len(campos) >= 5:
                try:
                    secuencia.append(int(campos[3]))
                    t_ms.append(int(campos[4]))
                except ValueError:
                    secuencia.append(n)
                    t_ms.append((n - 1) * 10)
            else:
                secuencia.append(n)
                t_ms.append((n - 1) * 10)

            if len(campos) >= 6 and campos[5].strip():
                try:
                    utc.append(float(campos[5]))
                except ValueError:
                    utc.append(np.nan)
            else:
                utc.append(np.nan)

    if not x:
        raise ValueError(f"El archivo no contiene lecturas válidas:\n{ruta.name}")

    fs = _estimar_fs(t_ms)
    return Sesion(ruta.name, x, y, z, secuencia, t_ms, utc, fs)


class ProcesamientoPestana(QWidget):
    """Widget con las herramientas de análisis espectral."""

    def __init__(self, parent=None):
        super().__init__(parent)
        self.sesiones = []

        # ===================== Controles (izquierda) =====================
        lateral = QWidget()
        lateral.setFixedWidth(270)
        lateral_layout = QVBoxLayout(lateral)
        lateral_layout.setContentsMargins(0, 0, 0, 0)
        lateral_layout.setSpacing(9)

        lateral_layout.addWidget(self._titulo("Datos cargados"))
        fila_carga = QHBoxLayout()
        self.btn_cargar = QPushButton("Cargar CSV…")
        self.btn_cargar.clicked.connect(self._cargar)
        self.btn_quitar = QPushButton("Quitar")
        self.btn_quitar.setEnabled(False)
        self.btn_quitar.clicked.connect(self._quitar)
        fila_carga.addWidget(self.btn_cargar, 1)
        fila_carga.addWidget(self.btn_quitar)
        lateral_layout.addLayout(fila_carga)

        self.lista_sesiones = QListWidget()
        self.lista_sesiones.setSelectionMode(QAbstractItemView.SelectionMode.SingleSelection)
        self.lista_sesiones.currentRowChanged.connect(self._cambio_sesion)
        lateral_layout.addWidget(self.lista_sesiones, 1)

        lateral_layout.addWidget(self._titulo("Herramienta"))
        self.lista_herramientas = QListWidget()
        self.lista_herramientas.addItems(HERRAMIENTAS)
        self.lista_herramientas.setCurrentRow(0)
        self.lista_herramientas.currentRowChanged.connect(self._cambio_herramienta)
        lateral_layout.addWidget(self.lista_herramientas)

        lateral_layout.addWidget(self._titulo("Opciones"))
        self.eje_combo = QComboBox()
        self.eje_combo.addItems(["X", "Y", "Z", "Magnitud"])
        self.eje_combo.currentIndexChanged.connect(self._recalcular)
        lateral_layout.addWidget(self.eje_combo)

        self.ventana_combo = QComboBox()
        self.ventana_combo.addItems(VENTANAS.keys())
        self.ventana_combo.currentIndexChanged.connect(self._recalcular)
        lateral_layout.addWidget(self.ventana_combo)

        fila_fs = QHBoxLayout()
        fila_fs.addWidget(QLabel("fs (Hz)"))
        self.fs_edit = QLineEdit("100")
        self.fs_edit.editingFinished.connect(self._cambiar_fs)
        fila_fs.addWidget(self.fs_edit, 1)
        lateral_layout.addLayout(fila_fs)

        self.detrend_cb = QCheckBox("Quitar continua (detrend)")
        self.detrend_cb.setChecked(True)
        self.detrend_cb.toggled.connect(self._recalcular)
        lateral_layout.addWidget(self.detrend_cb)

        # ===================== Área de resultados (derecha) =====================
        self.paginas = QStackedWidget()
        self.paginas.addWidget(self._pagina_welch())
        self.paginas.addWidget(self._pagina_picos())
        self.paginas.addWidget(self._pagina_metricas())
        self.paginas.addWidget(self._pagina_comparativa())
        self.paginas.addWidget(self._pagina_espectrograma())
        self.paginas.addWidget(self._pagina_filtros())

        cuerpo = QHBoxLayout(self)
        cuerpo.setContentsMargins(24, 16, 24, 16)
        cuerpo.setSpacing(14)
        cuerpo.addWidget(lateral)
        cuerpo.addWidget(self.paginas, 1)

        # Dibuja el estado inicial (mensajes "carga un CSV") en la herramienta activa.
        self._recalcular()

    # ------------------------------------------------------------------ UI
    @staticmethod
    def _titulo(texto):
        etiqueta = QLabel(texto)
        etiqueta.setStyleSheet("font-weight: 700;")
        return etiqueta

    @staticmethod
    def _marco():
        marco = QFrame(objectName="consola")
        return marco

    def _pagina(self, alto=2.4):
        pagina = QWidget()
        layout = QVBoxLayout(pagina)
        layout.setContentsMargins(0, 0, 0, 0)
        layout.setSpacing(8)
        figura = Figure(facecolor=SUPERFICIE, layout="constrained")
        canvas = FigureCanvas(figura)
        canvas.setMinimumSize(340, 260)
        layout.addWidget(canvas, 1)
        return pagina, figura, canvas, layout

    def _pagina_welch(self):
        pagina, figura, canvas, layout = self._pagina()
        self.fig_welch, self.canvas_welch = figura, canvas
        self.ax_welch = figura.add_subplot(111)
        self._barra_exportar(layout, self._exportar_welch)
        return pagina

    def _pagina_picos(self):
        pagina, figura, canvas, layout = self._pagina()
        self.fig_picos, self.canvas_picos = figura, canvas
        self.ax_picos = figura.add_subplot(111)
        self.tabla_picos = QTableWidget(0, 2)
        self.tabla_picos.setHorizontalHeaderLabels(["Frecuencia (Hz)", "Magnitud (g)"])
        self.tabla_picos.horizontalHeader().setStretchLastSection(True)
        self.tabla_picos.setEditTriggers(QAbstractItemView.EditTrigger.NoEditTriggers)
        self.tabla_picos.setMaximumHeight(150)
        layout.addWidget(self.tabla_picos)
        self._barra_exportar(layout, self._exportar_picos)
        return pagina

    def _pagina_metricas(self):
        pagina, figura, canvas, layout = self._pagina()
        self.fig_metricas, self.canvas_metricas = figura, canvas
        self.ax_metricas = figura.add_subplot(111)
        self.tabla_metricas = QTableWidget(0, 2)
        self.tabla_metricas.setHorizontalHeaderLabels(["Métrica", "Valor"])
        self.tabla_metricas.horizontalHeader().setStretchLastSection(True)
        self.tabla_metricas.setEditTriggers(QAbstractItemView.EditTrigger.NoEditTriggers)
        self.tabla_metricas.setMaximumHeight(150)
        layout.addWidget(self.tabla_metricas)
        self._barra_exportar(layout, self._exportar_metricas)
        return pagina

    def _pagina_comparativa(self):
        pagina, figura, canvas, layout = self._pagina()
        self.fig_comparativa, self.canvas_comparativa = figura, canvas
        self.ax_comparativa = figura.add_subplot(111)
        self._barra_exportar(layout, self._exportar_comparativa)
        return pagina

    def _pagina_espectrograma(self):
        pagina, figura, canvas, layout = self._pagina()
        self.fig_espectrograma, self.canvas_espectrograma = figura, canvas
        self.ax_espectrograma = figura.add_subplot(111)
        self.cbar_espectrograma = None
        self._barra_exportar(layout, self._exportar_espectrograma)
        return pagina

    def _pagina_filtros(self):
        pagina, figura, canvas, layout = self._pagina(alto=4.2)
        self.fig_filtros, self.canvas_filtros = figura, canvas

        controles = QHBoxLayout()
        controles.addWidget(QLabel("Filtro"))
        self.filtro_tipo = QComboBox()
        self.filtro_tipo.addItems(["Pasa-altos", "Pasa-bajos", "Pasa-banda"])
        self.filtro_tipo.currentIndexChanged.connect(self._recalcular)
        controles.addWidget(self.filtro_tipo)
        controles.addWidget(QLabel("Corte(s) (Hz)"))
        self.filtro_corte = QLineEdit("1.0")
        self.filtro_corte.setPlaceholderText("p. ej. 1.0 o 1.0,15.0")
        self.filtro_corte.editingFinished.connect(self._recalcular)
        controles.addWidget(self.filtro_corte, 1)
        layout.insertLayout(0, controles)

        self.ax_filtro_tiempo = figura.add_subplot(211)
        self.ax_filtro_freq = figura.add_subplot(212)
        self._barra_exportar(layout, self._exportar_filtros)
        return pagina

    # ------------------------------------------------------- carga de datos
    def _cargar(self):
        rutas, _ = QFileDialog.getOpenFileNames(
            self,
            "Cargar sesiones",
            str(Path.home() / "AtlasX" / "Banco_Pruebas" / "Sesiones"),
            "Sesiones (*.csv *.CSV *.part);;Todos los archivos (*)",
        )
        for ruta in rutas:
            try:
                sesion = cargar_csv(ruta)
            except (OSError, ValueError) as error:
                QMessageBox.warning(self, "No se pudo cargar", str(error))
                continue
            self.sesiones.append(sesion)
            self.lista_sesiones.addItem(sesion.nombre)
        if rutas and self.sesiones:
            self.lista_sesiones.setCurrentRow(len(self.sesiones) - 1)
        self._actualizar_controles()

    def _quitar(self):
        fila = self.lista_sesiones.currentRow()
        if 0 <= fila < len(self.sesiones):
            self.sesiones.pop(fila)
            self.lista_sesiones.takeItem(fila)
        self._actualizar_controles()
        self._recalcular()

    def _actualizar_controles(self):
        self.btn_quitar.setEnabled(bool(self.sesiones))

    def _sesion_actual(self):
        fila = self.lista_sesiones.currentRow()
        if 0 <= fila < len(self.sesiones):
            return self.sesiones[fila]
        return None

    def _cambio_sesion(self, fila):
        sesion = self._sesion_actual()
        if sesion is not None:
            self.fs_edit.setText(f"{sesion.fs:g}")
        self._recalcular()

    def _cambio_herramienta(self, fila):
        self.paginas.setCurrentIndex(fila)
        self._recalcular()

    def _cambiar_fs(self):
        sesion = self._sesion_actual()
        if sesion is None:
            return
        try:
            fs = float(self.fs_edit.text())
            if 0 < fs < 100000:
                sesion.fs = fs
        except ValueError:
            pass
        self.fs_edit.setText(f"{sesion.fs:g}")
        self._recalcular()

    # ------------------------------------------------------------ análisis
    def _eje_datos(self, sesion):
        eje = self.eje_combo.currentText()
        if eje == "X":
            return sesion.x
        if eje == "Y":
            return sesion.y
        if eje == "Z":
            return sesion.z
        return np.sqrt(sesion.x ** 2 + sesion.y ** 2 + sesion.z ** 2)

    def _color_eje(self):
        """Color de la curva según el eje elegido (misma paleta que la pestaña de visualización)."""
        return EJES_COLORES.get(self.eje_combo.currentText(), ORO)

    def _senal(self):
        sesion = self._sesion_actual()
        if sesion is None:
            return None
        datos = self._eje_datos(sesion)
        if self.detrend_cb.isChecked():
            datos = signal.detrend(datos)
        return sesion, datos

    def _espectro(self, sesion):
        datos = self._eje_datos(sesion)
        fs = sesion.fs
        nperseg = min(1024, max(8, len(datos)))
        if len(datos) < 8:
            return None, None
        ventana = VENTANAS.get(self.ventana_combo.currentText(), "hann")
        f, pxx = signal.welch(
            datos,
            fs=fs,
            window=ventana,
            nperseg=nperseg,
            noverlap=nperseg // 2,
            scaling="spectrum",
            detrend="constant" if self.detrend_cb.isChecked() else False,
        )
        return f, np.sqrt(pxx)

    def _recalcular(self):
        indice = self.lista_herramientas.currentRow()
        if indice == 0:
            self._actualizar_welch()
        elif indice == 1:
            self._actualizar_picos()
        elif indice == 2:
            self._actualizar_metricas()
        elif indice == 3:
            self._actualizar_comparativa()
        elif indice == 4:
            self._actualizar_espectrograma()
        elif indice == 5:
            self._actualizar_filtros()

    def _estilizar(self, ax):
        ax.set_facecolor(GRAFICA)
        ax.tick_params(colors=TEXTO, labelsize=8)
        for espina in ax.spines.values():
            espina.set_color(LINEA)
        ax.grid(True, alpha=0.2, color=LINEA)
        ax.xaxis.label.set_color(TEXTO)
        ax.yaxis.label.set_color(TEXTO)
        ax.title.set_color(TEXTO)
        _, etiquetas = ax.get_legend_handles_labels()
        if etiquetas:
            ax.legend(facecolor=SUPERFICIE, edgecolor=LINEA, labelcolor=TEXTO, fontsize=8)

    def _vacio(self, ax, mensaje):
        ax.clear()
        ax.set_facecolor(GRAFICA)
        ax.text(0.5, 0.5, mensaje, transform=ax.transAxes, ha="center", va="center",
                color=SECUNDARIO, fontsize=11)
        ax.set_xticks([])
        ax.set_yticks([])

    # ------------------------------------------------------- herramientas
    def _actualizar_welch(self):
        ax = self.ax_welch
        resultado = self._senal()
        if resultado is None:
            self._vacio(ax, "Carga un CSV para ver el espectro")
            self.canvas_welch.draw_idle()
            return
        sesion, datos = resultado
        f, mag = self._espectro(sesion)
        if f is None:
            self._vacio(ax, "Se necesitan más muestras")
            self.canvas_welch.draw_idle()
            return
        ax.clear()
        ax.plot(f, mag, color=self._color_eje(), linewidth=1.5)
        ax.set_xlim(0, sesion.fs / 2)
        ax.set_xlabel("Frecuencia (Hz)")
        ax.set_ylabel("Magnitud (g)")
        ax.set_title(f"{sesion.nombre} · eje {self.eje_combo.currentText()}")
        self._estilizar(ax)
        self.canvas_welch.draw_idle()

    def _actualizar_picos(self):
        ax = self.ax_picos
        self.tabla_picos.setRowCount(0)
        resultado = self._senal()
        if resultado is None:
            self._vacio(ax, "Carga un CSV para detectar picos")
            self.canvas_picos.draw_idle()
            return
        sesion, datos = resultado
        f, mag = self._espectro(sesion)
        if f is None:
            self._vacio(ax, "Se necesitan más muestras")
            self.canvas_picos.draw_idle()
            return
        ax.clear()
        ax.plot(f, mag, color=self._color_eje(), linewidth=1.5)
        umbral = np.max(mag) * 0.05
        picos, _ = signal.find_peaks(mag, height=umbral, distance=5)
        if picos.size:
            ax.plot(f[picos], mag[picos], "o", color=TEXTO)
        ax.set_xlim(0, sesion.fs / 2)
        ax.set_xlabel("Frecuencia (Hz)")
        ax.set_ylabel("Magnitud (g)")
        self._estilizar(ax)
        for i, p in enumerate(picos):
            self.tabla_picos.insertRow(i)
            self.tabla_picos.setItem(i, 0, QTableWidgetItem(f"{f[p]:.3f}"))
            self.tabla_picos.setItem(i, 1, QTableWidgetItem(f"{mag[p]:.6g}"))
        self.canvas_picos.draw_idle()

    def _actualizar_metricas(self):
        ax = self.ax_metricas
        self.tabla_metricas.setRowCount(0)
        resultado = self._senal()
        if resultado is None:
            self._vacio(ax, "Carga un CSV para calcular métricas")
            self.canvas_metricas.draw_idle()
            return
        sesion, datos = resultado
        f, mag = self._espectro(sesion)
        if f is None:
            self._vacio(ax, "Se necesitan más muestras")
            self.canvas_metricas.draw_idle()
            return

        i_max = int(np.argmax(mag))
        f_principal = f[i_max]
        mag_principal = mag[i_max]
        energia = float(np.trapezoid(mag, f))
        rms = float(np.sqrt(np.mean(datos ** 2)))
        ocupadas = f[mag > np.max(mag) * 0.05]
        ancho = float(ocupadas[-1] - ocupadas[0]) if ocupadas.size else 0.0

        ax.clear()
        ax.plot(f, mag, color=self._color_eje(), linewidth=1.5)
        ax.plot([f_principal], [mag_principal], "o", color=TEXTO)
        ax.set_xlim(0, sesion.fs / 2)
        ax.set_xlabel("Frecuencia (Hz)")
        ax.set_ylabel("Magnitud (g)")
        self._estilizar(ax)

        filas = [
            ("Pico principal (Hz)", f"{f_principal:.3f}"),
            ("Magnitud del pico (g)", f"{mag_principal:.6g}"),
            ("Energía espectral (g·Hz)", f"{energia:.6g}"),
            ("RMS (g)", f"{rms:.6g}"),
            ("Ancho de banda ocupado (Hz)", f"{ancho:.3f}"),
            ("Frecuencia de muestreo (Hz)", f"{sesion.fs:g}"),
            ("Muestras", str(len(datos))),
        ]
        for i, (nombre, valor) in enumerate(filas):
            self.tabla_metricas.insertRow(i)
            self.tabla_metricas.setItem(i, 0, QTableWidgetItem(nombre))
            self.tabla_metricas.setItem(i, 1, QTableWidgetItem(valor))
        self.canvas_metricas.draw_idle()

    def _actualizar_comparativa(self):
        ax = self.ax_comparativa
        if not self.sesiones:
            self._vacio(ax, "Carga al menos un CSV para comparar")
            self.canvas_comparativa.draw_idle()
            return
        fs_max = min(s.fs for s in self.sesiones)
        f_comun = np.linspace(0, fs_max / 2, 512)
        ax.clear()
        for sesion in self.sesiones:
            f, mag = self._espectro(sesion)
            if f is None:
                continue
            ax.plot(f_comun, np.interp(f_comun, f, mag), linewidth=1.4, label=sesion.nombre)
        ax.set_xlabel("Frecuencia (Hz)")
        ax.set_ylabel("Magnitud (g)")
        ax.set_title(f"Promedio comparativo · eje {self.eje_combo.currentText()}")
        ax.set_xlim(0, fs_max / 2)
        self._estilizar(ax)
        self.canvas_comparativa.draw_idle()

    def _actualizar_espectrograma(self):
        ax = self.ax_espectrograma
        resultado = self._senal()
        if resultado is None:
            self._vacio(ax, "Carga un CSV para ver el espectrograma")
            self.canvas_espectrograma.draw_idle()
            return
        sesion, datos = resultado
        if len(datos) < 32:
            self._vacio(ax, "Se necesitan más muestras")
            self.canvas_espectrograma.draw_idle()
            return
        fs = sesion.fs
        nperseg = min(256, max(16, len(datos) // 2))
        f, t, sxx = signal.spectrogram(datos, fs=fs, nperseg=nperseg, noverlap=nperseg // 2)
        ax.clear()
        malla = ax.pcolormesh(t, f, 10 * np.log10(sxx + 1e-20), shading="gouraud", cmap="inferno")
        if self.cbar_espectrograma is None:
            cbar = self.fig_espectrograma.colorbar(malla, ax=ax)
            cbar.set_label("dB", color=TEXTO)
            cbar.ax.tick_params(colors=TEXTO, labelsize=8)
            cbar.ax.yaxis.set_tick_params(color=TEXTO)
            for espina in cbar.ax.spines.values():
                espina.set_color(LINEA)
            cbar.outline.set_edgecolor(LINEA)
            self.cbar_espectrograma = cbar
        else:
            self.cbar_espectrograma.update_normal(malla)
        ax.set_ylim(0, fs / 2)
        ax.set_xlabel("Tiempo (s)")
        ax.set_ylabel("Frecuencia (Hz)")
        ax.set_title(f"{sesion.nombre} · eje {self.eje_combo.currentText()}")
        ax.tick_params(colors=TEXTO, labelsize=8)
        for espina in ax.spines.values():
            espina.set_color(LINEA)
        ax.xaxis.label.set_color(TEXTO)
        ax.yaxis.label.set_color(TEXTO)
        ax.title.set_color(TEXTO)
        self.canvas_espectrograma.draw_idle()

    def _actualizar_filtros(self):
        ax_t = self.ax_filtro_tiempo
        ax_f = self.ax_filtro_freq
        sesion = self._sesion_actual()
        if sesion is None:
            self._vacio(ax_t, "Carga un CSV para filtrar")
            self._vacio(ax_f, "")
            self.canvas_filtros.draw_idle()
            return
        datos = self._eje_datos(sesion)
        if self.detrend_cb.isChecked():
            datos = signal.detrend(datos)
        filtrado = self._aplicar_filtro(datos, sesion.fs)
        t = np.arange(len(datos)) / sesion.fs

        ax_t.clear()
        ax_t.plot(t, datos, color=SECUNDARIO, linewidth=0.8, alpha=0.7, label="Original")
        ax_t.plot(t, filtrado, color=self._color_eje(), linewidth=1.2, label="Filtrada")
        ax_t.set_xlabel("Tiempo (s)")
        ax_t.set_ylabel("Aceleración (g)")
        self._estilizar(ax_t)

        nperseg = min(1024, max(8, len(filtrado)))
        f, pxx = signal.welch(
            filtrado,
            fs=sesion.fs,
            window="hann",
            nperseg=nperseg,
            noverlap=nperseg // 2,
            scaling="spectrum",
            detrend="constant" if self.detrend_cb.isChecked() else False,
        )
        ax_f.clear()
        ax_f.plot(f, np.sqrt(pxx), color=self._color_eje(), linewidth=1.5)
        ax_f.set_xlim(0, sesion.fs / 2)
        ax_f.set_xlabel("Frecuencia (Hz)")
        ax_f.set_ylabel("Magnitud (g)")
        self._estilizar(ax_f)
        self.canvas_filtros.draw_idle()

    def _aplicar_filtro(self, datos, fs):
        tipo = self.filtro_tipo.currentText()
        try:
            cortes = [float(c.strip()) for c in self.filtro_corte.text().split(",") if c.strip()]
        except ValueError:
            return datos
        if not cortes:
            return datos
        nyq = fs / 2.0
        try:
            if tipo == "Pasa-altos":
                sos = signal.butter(4, cortes[0] / nyq, btype="high", output="sos")
            elif tipo == "Pasa-bajos":
                sos = signal.butter(4, cortes[0] / nyq, btype="low", output="sos")
            elif tipo == "Pasa-banda" and len(cortes) >= 2:
                sos = signal.butter(4, [cortes[0] / nyq, cortes[1] / nyq], btype="band", output="sos")
            else:
                return datos
            return signal.sosfiltfilt(sos, datos)
        except (ValueError, IndexError):
            return datos

    # ------------------------------------------------------------ exportar
    def _barra_exportar(self, layout, handler):
        fila = QHBoxLayout()
        fila.addStretch(1)
        boton = QPushButton("Exportar…")
        boton.clicked.connect(handler)
        fila.addWidget(boton)
        layout.insertLayout(0, fila)

    def _ruta_exportar(self, sugerido):
        ruta, _ = QFileDialog.getSaveFileName(
            self, "Exportar análisis", sugerido, "CSV (*.csv)"
        )
        if not ruta:
            return None
        return Path(ruta).with_suffix("")

    @staticmethod
    def _tabla_a_csv(tabla, ruta):
        with open(ruta, "w", newline="", encoding="utf-8") as archivo:
            escritor = csv.writer(archivo)
            escritor.writerow(
                [tabla.horizontalHeaderItem(c).text() for c in range(tabla.columnCount())]
            )
            for fila in range(tabla.rowCount()):
                escritor.writerow(
                    [tabla.item(fila, c).text() for c in range(tabla.columnCount())]
                )

    def _guardar(self, figura, base):
        figura.savefig(base.with_suffix(".png"), dpi=150, facecolor=figura.get_facecolor())
        QMessageBox.information(self, "Exportado", f"{base.name}.csv  y  {base.name}.png")

    def _exportar_welch(self):
        sesion = self._sesion_actual()
        if sesion is None:
            QMessageBox.warning(self, "Sin datos", "Carga un CSV antes de exportar.")
            return
        f, mag = self._espectro(sesion)
        if f is None:
            QMessageBox.warning(self, "Sin datos", "Se necesitan más muestras.")
            return
        base = self._ruta_exportar(f"welch_{Path(sesion.nombre).stem}")
        if base is None:
            return
        with open(base.with_suffix(".csv"), "w", newline="", encoding="utf-8") as archivo:
            escritor = csv.writer(archivo)
            escritor.writerow(["frequency_hz", "magnitude_g"])
            escritor.writerows(zip(f, mag))
        self._guardar(self.fig_welch, base)

    def _exportar_picos(self):
        sesion = self._sesion_actual()
        if sesion is None:
            QMessageBox.warning(self, "Sin datos", "Carga un CSV antes de exportar.")
            return
        if self.tabla_picos.rowCount() == 0:
            QMessageBox.warning(self, "Sin picos", "No hay picos detectados para exportar.")
            return
        base = self._ruta_exportar(f"picos_{Path(sesion.nombre).stem}")
        if base is None:
            return
        self._tabla_a_csv(self.tabla_picos, base.with_suffix(".csv"))
        self._guardar(self.fig_picos, base)

    def _exportar_metricas(self):
        sesion = self._sesion_actual()
        if sesion is None:
            QMessageBox.warning(self, "Sin datos", "Carga un CSV antes de exportar.")
            return
        if self.tabla_metricas.rowCount() == 0:
            QMessageBox.warning(self, "Sin datos", "No hay métricas para exportar.")
            return
        base = self._ruta_exportar(f"metricas_{Path(sesion.nombre).stem}")
        if base is None:
            return
        self._tabla_a_csv(self.tabla_metricas, base.with_suffix(".csv"))
        self._guardar(self.fig_metricas, base)

    def _exportar_comparativa(self):
        if not self.sesiones:
            QMessageBox.warning(self, "Sin datos", "Carga al menos un CSV antes de exportar.")
            return
        fs_max = min(s.fs for s in self.sesiones)
        f_comun = np.linspace(0, fs_max / 2, 512)
        base = self._ruta_exportar("comparativa")
        if base is None:
            return
        columnas = []
        for sesion in self.sesiones:
            f, mag = self._espectro(sesion)
            columnas.append(np.interp(f_comun, f, mag) if f is not None else np.zeros_like(f_comun))
        with open(base.with_suffix(".csv"), "w", newline="", encoding="utf-8") as archivo:
            escritor = csv.writer(archivo)
            escritor.writerow(["frequency_hz"] + [s.nombre for s in self.sesiones])
            for i, fv in enumerate(f_comun):
                escritor.writerow([fv] + [col[i] for col in columnas])
        self._guardar(self.fig_comparativa, base)

    def _exportar_espectrograma(self):
        resultado = self._senal()
        if resultado is None:
            QMessageBox.warning(self, "Sin datos", "Carga un CSV antes de exportar.")
            return
        sesion, datos = resultado
        if len(datos) < 32:
            QMessageBox.warning(self, "Sin datos", "Se necesitan más muestras.")
            return
        fs = sesion.fs
        nperseg = min(256, max(16, len(datos) // 2))
        f, t, sxx = signal.spectrogram(datos, fs=fs, nperseg=nperseg, noverlap=nperseg // 2)
        db = 10 * np.log10(sxx + 1e-20)
        base = self._ruta_exportar(f"espectrograma_{Path(sesion.nombre).stem}")
        if base is None:
            return
        with open(base.with_suffix(".csv"), "w", newline="", encoding="utf-8") as archivo:
            escritor = csv.writer(archivo)
            escritor.writerow(["frequency_hz"] + [f"{tv:.3f}" for tv in t])
            for i, fv in enumerate(f):
                escritor.writerow([fv] + list(db[i]))
        self._guardar(self.fig_espectrograma, base)

    def _exportar_filtros(self):
        sesion = self._sesion_actual()
        if sesion is None:
            QMessageBox.warning(self, "Sin datos", "Carga un CSV antes de exportar.")
            return
        datos = self._eje_datos(sesion)
        if self.detrend_cb.isChecked():
            datos = signal.detrend(datos)
        filtrado = self._aplicar_filtro(datos, sesion.fs)
        t = np.arange(len(datos)) / sesion.fs
        base = self._ruta_exportar(f"filtros_{Path(sesion.nombre).stem}")
        if base is None:
            return
        with open(base.with_suffix(".csv"), "w", newline="", encoding="utf-8") as archivo:
            escritor = csv.writer(archivo)
            escritor.writerow(["t_s", "original_g", "filtrada_g"])
            escritor.writerows(zip(t, datos, filtrado))
        self._guardar(self.fig_filtros, base)
