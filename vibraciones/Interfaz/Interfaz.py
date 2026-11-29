import sys
import os
import csv
import serial
import serial.tools.list_ports
from collections import deque

from datetime import datetime

from PyQt6.QtSvgWidgets import QSvgWidget

from PyQt6.QtWidgets import (
    QApplication,
    QWidget,
    QLabel,
    QPushButton,
    QVBoxLayout,
    QHBoxLayout,
    QGridLayout,
    QMessageBox,
    QFrame,
    QFileDialog,
    QComboBox,
    QLineEdit,
    QSizePolicy,
)

from PyQt6.QtCore import Qt, QTimer
from PyQt6.QtGui import QPixmap, QFont

import matplotlib

matplotlib.use("QtAgg")

from matplotlib.backends.backend_qtagg import FigureCanvasQTAgg as FigureCanvas
from matplotlib.figure import Figure


class SpectraCanvas(FigureCanvas):
    def __init__(self, parent=None):
        self.fig = Figure(figsize=(10, 6), facecolor="#0E1E2E")
        # Subplot para Espectro (FFT)
        self.ax = self.fig.add_subplot(211)
        # Subplot para Osciloscopio RAW
        self.ax_raw = self.fig.add_subplot(212)

        super().__init__(self.fig)
        self.setParent(parent)
        self.ax.set_facecolor("#1E3A50")
        self.ax_raw.set_facecolor("#1E3A50")
        self.fig.tight_layout(pad=3.0)


class SismografoApp(QWidget):
    def __init__(self):
        super().__init__()

        self.setWindowTitle("MONUMENTA SPECTRA - Monitoreo Estructural")
        self.resize(1200, 900)

        # =========================
        # COLORES
        # =========================
        self.color_bg_dark = "#0E1E2E"
        self.color_bg_mid = "#132539"
        self.color_bg_light = "#1A3050"
        self.color_accent = "#907741"
        self.color_text_light = "#E8E8E8"

        self.setStyleSheet(f"""
            QWidget {{
                background-color: {self.color_bg_dark};
                color: {self.color_text_light};
                font-family: Segoe UI;
            }}

            QFrame {{
                background-color: {self.color_bg_mid};
                border-radius: 10px;
            }}

            QPushButton {{
                background-color: {self.color_accent};
                color: white;
                border-radius: 6px;
                padding: 8px;
                font-weight: bold;
            }}

            QPushButton:hover {{
                background-color: #A88554;
            }}

            QLineEdit, QComboBox {{
                background-color: white;
                color: black;
                padding: 5px;
                border-radius: 4px;
            }}
        """)

        # =========================
        # SERIAL
        # =========================
        self.ser = None
        self.running = False
        self.line_buffer = ""
        self.connected_port = None  # Puerto actualmente conectado
        self.connected_baud = None  # Baudrate actual
        self.reconnect_attempts = 0  # Contador de intentos
        self.max_reconnect_attempts = 10  # Máximo de reintentos
        self.reconnect_delay = 500  # Milisegundos entre reintentos
        self.is_reconnecting = False  # Bandera de reconexión

        # =========================
        # ESPECTRO Y ESTADO
        # =========================
        self.en_espectro = False
        self.freqs = []
        self.mags = []

        self.freqs_tmp = []
        self.mags_tmp = []

        # =========================
        # SALUD ESTRUCTURAL
        # =========================
        self.damage_index = 0.0
        self.estado_di = 0
        self.calibrado = False
        self.mediciones_calib = 0

        # =========================
        # HISTORIAL SESION
        # =========================
        self.session_spectra = []

        # =========================
        # MONITOREO RAW Y LATENCIA
        # =========================
        self.raw_x = deque(maxlen=100)  # Últimas 100 muestras (1 seg a 100Hz)
        self.raw_y = deque(maxlen=100)
        self.raw_z = deque(maxlen=100)
        self.firmware_peaks = []  # Almacena picos recibidos de UART
        self.mcu_latency = "—"  # Tiempo T2
        self.is_warming_up = True  # Estado inicial del filtro HP

        # =========================
        # INFORMACIÓN ALGORITMO MEJORADO
        # =========================
        self.n_candidatos = 0  # Picos candidatos detectados
        self.n_picos_aceptados = 0  # Picos tras filtrado
        self.mag_max_espectro = 0.0  # Magnitud máxima del espectro
        self.tiempo_deteccion_ms = 0  # Tiempo de detección en ms
        self.picos_con_snr = []  # Lista de (freq, mag, snr) para visualización mejorada

        self.setup_ui()

        # Timer principal
        self.timer = QTimer()
        self.timer.timeout.connect(self.update_loop)
        self.timer.start(100)

        # Timer para reconexión automática
        self.reconnect_timer = QTimer()
        self.reconnect_timer.timeout.connect(self.attempt_reconnect)
        self.reconnect_timer.setInterval(self.reconnect_delay)

    # =========================================================
    # UI
    # =========================================================
    def setup_ui(self):
        main_layout = QVBoxLayout()

        # =========================
        # HEADER
        # =========================

        header = QHBoxLayout()

        svg_path = os.path.join(os.path.dirname(__file__), "Logo", "Logo.svg")

        if os.path.exists(svg_path):

            svg_widget = QSvgWidget(svg_path)

            svg_widget.setFixedSize(688, 90)
            svg_widget.setSizePolicy(
                QSizePolicy.Policy.Expanding, QSizePolicy.Policy.Expanding
            )

            header.addWidget(svg_widget)

        header.addStretch()

        main_layout.addLayout(header)

        # =========================
        # PANEL CONEXION
        # =========================
        connection_frame = QFrame()
        connection_layout = QGridLayout()

        connection_layout.addWidget(QLabel("Puerto COM:"), 0, 0)

        self.combo_ports = QComboBox()
        self.combo_ports.setMinimumWidth(150)
        connection_layout.addWidget(self.combo_ports, 0, 1)

        self.btn_refresh = QPushButton("🔄 Actualizar")
        self.btn_refresh.clicked.connect(self.actualizar_puertos)
        connection_layout.addWidget(self.btn_refresh, 0, 2)

        connection_layout.addWidget(QLabel("Baudrate:"), 0, 3)

        self.input_baud = QLineEdit("115200")
        self.input_baud.setMaximumWidth(120)
        connection_layout.addWidget(self.input_baud, 0, 4)

        self.btn_connect = QPushButton("🔗 Conectar")
        self.btn_connect.clicked.connect(self.toggle_connection)
        connection_layout.addWidget(self.btn_connect, 0, 5)

        self.lbl_status = QLabel("● Desconectado")
        self.lbl_status.setStyleSheet("color: #E74C3C; font-weight: bold;")
        connection_layout.addWidget(self.lbl_status, 0, 6)

        self.lbl_reconnect = QLabel("—")
        self.lbl_reconnect.setStyleSheet("color: #F39C12; font-size: 9px;")
        connection_layout.addWidget(self.lbl_reconnect, 1, 5, 1, 2)

        self.lbl_debug = QLabel("—")
        self.lbl_debug.setStyleSheet("color: #95A5A6;")
        connection_layout.addWidget(self.lbl_debug, 1, 0, 1, 3)

        self.lbl_spectrum_debug = QLabel("Espectros: 0 | DI: —")
        self.lbl_spectrum_debug.setStyleSheet("color: #95A5A6; font-size: 8px;")
        connection_layout.addWidget(self.lbl_spectrum_debug, 2, 0, 1, 7)

        connection_frame.setLayout(connection_layout)
        main_layout.addWidget(connection_frame)

        # =========================
        # PANEL SALUD
        # =========================
        health_frame = QFrame()
        health_layout = QHBoxLayout()

        self.lbl_di = QLabel("DI: —")
        self.lbl_di.setFont(QFont("Consolas", 16, QFont.Weight.Bold))

        self.lbl_estado = QLabel("SIN CALIBRAR")
        self.lbl_estado.setFont(QFont("Segoe UI", 12, QFont.Weight.Bold))

        self.lbl_calib = QLabel("Pendiente")
        self.lbl_calib.setFont(QFont("Segoe UI", 11, QFont.Weight.Bold))

        self.lbl_latency = QLabel("Latencia MCU: —")
        self.lbl_latency.setStyleSheet("color: #95A5A6; font-size: 10px;")

        self.lbl_picos = QLabel("Picos: —")
        self.lbl_picos.setStyleSheet("color: #95A5A6; font-size: 10px;")

        health_layout.addWidget(self.lbl_di)
        health_layout.addSpacing(40)
        health_layout.addWidget(self.lbl_estado)
        health_layout.addSpacing(40)
        health_layout.addWidget(self.lbl_calib)
        health_layout.addSpacing(20)
        health_layout.addWidget(self.lbl_latency)
        health_layout.addSpacing(20)
        health_layout.addWidget(self.lbl_picos)
        health_layout.addStretch()

        health_frame.setLayout(health_layout)
        main_layout.addWidget(health_frame)

        # =========================
        # PANEL ALGORITMO DE PICOS (NUEVO)
        # =========================
        peaks_algo_frame = QFrame()
        peaks_algo_layout = QHBoxLayout()

        self.lbl_candidatos = QLabel("Candidatos: —")
        self.lbl_candidatos.setStyleSheet("color: #F39C12; font-size: 9px;")

        self.lbl_picos_aceptados = QLabel("Aceptados: —")
        self.lbl_picos_aceptados.setStyleSheet("color: #2ECC71; font-size: 9px;")

        self.lbl_mag_max = QLabel("Mag Max: —")
        self.lbl_mag_max.setStyleSheet("color: #3498DB; font-size: 9px;")

        self.lbl_tiempo_deteccion = QLabel("T Detección: —")
        self.lbl_tiempo_deteccion.setStyleSheet("color: #95A5A6; font-size: 9px;")

        self.lbl_picos_snr = QLabel("Picos (SNR): —")
        self.lbl_picos_snr.setStyleSheet("color: #E8E8E8; font-size: 9px;")

        peaks_algo_layout.addWidget(self.lbl_candidatos)
        peaks_algo_layout.addSpacing(15)
        peaks_algo_layout.addWidget(self.lbl_picos_aceptados)
        peaks_algo_layout.addSpacing(15)
        peaks_algo_layout.addWidget(self.lbl_mag_max)
        peaks_algo_layout.addSpacing(15)
        peaks_algo_layout.addWidget(self.lbl_tiempo_deteccion)
        peaks_algo_layout.addSpacing(15)
        peaks_algo_layout.addWidget(self.lbl_picos_snr)
        peaks_algo_layout.addStretch()

        peaks_algo_frame.setLayout(peaks_algo_layout)
        main_layout.addWidget(peaks_algo_frame)

        # =========================
        # BOTONES CSV
        # =========================
        csv_frame = QFrame()
        csv_layout = QHBoxLayout()

        self.btn_save_current = QPushButton("💾 Guardar espectro actual")
        self.btn_save_current.clicked.connect(self.save_current_spectrum)

        self.btn_save_session = QPushButton("📁 Guardar sesión completa")
        self.btn_save_session.clicked.connect(self.save_session_spectra)

        self.btn_clear_session = QPushButton("🗑 Limpiar sesión")
        self.btn_clear_session.clicked.connect(self.clear_session)

        csv_layout.addWidget(self.btn_save_current)
        csv_layout.addWidget(self.btn_save_session)
        csv_layout.addWidget(self.btn_clear_session)
        csv_layout.addStretch()

        csv_frame.setLayout(csv_layout)
        main_layout.addWidget(csv_frame)

        # =========================
        # GRAFICO
        # =========================
        self.canvas = SpectraCanvas(self)
        self.canvas.setSizePolicy(
            QSizePolicy.Policy.Expanding, QSizePolicy.Policy.Expanding
        )

        main_layout.addWidget(self.canvas)

        self.setLayout(main_layout)

        self.actualizar_puertos()

    # =========================================================
    # SERIAL
    # =========================================================
    def actualizar_puertos(self):
        self.combo_ports.clear()

        ports = serial.tools.list_ports.comports()

        for port in ports:
            self.combo_ports.addItem(port.device)

    def toggle_connection(self):
        if not self.running:
            self.connect_serial()
        else:
            self.disconnect_serial(user_requested=True)

    def connect_serial(self):
        port = self.combo_ports.currentText()

        if not port:
            QMessageBox.warning(self, "Advertencia", "Selecciona un puerto COM")
            return

        try:
            baudrate = int(self.input_baud.text())

            self.ser = serial.Serial(port, baudrate, timeout=0)

            self.running = True
            self.connected_port = port
            self.connected_baud = baudrate
            self.line_buffer = ""
            self.is_reconnecting = False
            self.reconnect_attempts = 0
            self.reconnect_timer.stop()

            self.btn_connect.setText("🔌 Desconectar")

            self.lbl_status.setText(f"● Conectado: {port}")
            self.lbl_status.setStyleSheet("color: #2ECC71; font-weight: bold;")
            self.lbl_reconnect.setText("—")

        except Exception as e:
            QMessageBox.critical(self, "Error", f"No se pudo abrir el puerto:\n\n{e}")

    def disconnect_serial(self, user_requested=False):
        """
        Desconecta el puerto serial.
        Si user_requested=True, el usuario pidió desconectar (no reconectar automáticamente).
        Si user_requested=False, fue una desconexión por error (intentar reconectar).
        """
        if user_requested:
            self.running = False
            self.is_reconnecting = False
            self.reconnect_timer.stop()

        if self.ser and self.ser.is_open:
            try:
                self.ser.close()
            except:
                pass

        if user_requested:
            self.btn_connect.setText("🔗 Conectar")
            self.lbl_status.setText("● Desconectado")
            self.lbl_status.setStyleSheet("color: #E74C3C; font-weight: bold;")
            self.lbl_reconnect.setText("—")
            self.connected_port = None
            self.connected_baud = None

    def attempt_reconnect(self):
        """Intenta reconectarse automáticamente al puerto."""
        self.reconnect_attempts += 1

        if self.reconnect_attempts > self.max_reconnect_attempts:
            # Máximo de reintentos alcanzado
            self.is_reconnecting = False
            self.reconnect_timer.stop()
            self.lbl_status.setText("● Desconectado (Máx. reintentos)")
            self.lbl_status.setStyleSheet("color: #E74C3C; font-weight: bold;")
            self.lbl_reconnect.setText("—")
            return

        try:
            # Intentar reconectar
            self.ser = serial.Serial(
                self.connected_port, self.connected_baud, timeout=0
            )
            self.running = True
            self.is_reconnecting = False
            self.reconnect_timer.stop()
            self.reconnect_attempts = 0
            self.line_buffer = ""

            self.lbl_status.setText(f"● Reconectado: {self.connected_port}")
            self.lbl_status.setStyleSheet("color: #2ECC71; font-weight: bold;")
            self.lbl_reconnect.setText("✓ Reconectado")

        except Exception as e:
            # Reconexión fallida, seguir intentando
            self.lbl_reconnect.setText(
                f"⟲ Reconectando... ({self.reconnect_attempts}/{self.max_reconnect_attempts})"
            )

    # =========================================================
    # LOOP PRINCIPAL
    # =========================================================
    def update_loop(self):
        self.read_serial_data()
        self.update_health_labels()
        self.update_plot()

    # =========================================================
    # LECTURA SERIAL
    # =========================================================
    def read_serial_data(self):
        if not (self.ser and self.ser.is_open):
            # Puerto cerrado/desconectado
            if self.running and not self.is_reconnecting:
                # Iniciar reconexión automática
                self.is_reconnecting = True
                self.reconnect_attempts = 0
                self.lbl_status.setText("● Desconectado (Reconectando...)")
                self.lbl_status.setStyleSheet("color: #F39C12; font-weight: bold;")
                self.reconnect_timer.start()
            return

        try:
            n = self.ser.in_waiting

            if n == 0:
                return

            raw = self.ser.read(n)

            self.line_buffer += raw.decode("utf-8", errors="ignore")

        except (serial.SerialException, OSError, AttributeError) as e:
            # Excepción al leer: puerto desconectado
            if self.running and not self.is_reconnecting:
                self.is_reconnecting = True
                self.reconnect_attempts = 0
                self.lbl_status.setText("● Desconectado (Reconectando...)")
                self.lbl_status.setStyleSheet("color: #F39C12; font-weight: bold;")
                self.reconnect_timer.start()
            return
        except Exception:
            return

        while "\n" in self.line_buffer:
            line, self.line_buffer = self.line_buffer.split("\n", 1)

            line = line.strip()

            if line:
                self.process_line(line)

    def process_line(self, line):
        if line.startswith("[BOOT] fw=BANCO_PRUEBAS "):
            sensor = next((campo[7:] for campo in line.split() if campo.startswith("sensor=")), "NINGUNO")
            self.lbl_status.setText(f"Banco de pruebas · {sensor}")
            self.is_warming_up = False
            return

        self.lbl_debug.setText(line[:80])

        # 1. Monitoreo RAW (Osciloscopio)
        if line.startswith("RAW,"):
            try:
                parts = line.split(",")
                x = float(parts[1].strip())
                y = float(parts[2].strip())
                z = float(parts[3].strip())
                self.raw_x.append(x)
                self.raw_y.append(y)
                self.raw_z.append(z)
            except Exception as e:
                pass
            return

        # 2. Estado de Filtro HP
        if "[HP] Filtro en regimen" in line:
            self.is_warming_up = False
            return

        # 3. Latencia de Procesamiento T2
        if line.startswith("T2:"):
            try:
                self.mcu_latency = line.split("termino en ")[1]
                self.lbl_latency.setText(f"Latencia MCU: {self.mcu_latency}")
            except:
                pass
            return

        # 4. Picos detectados por Firmware - TAMBIÉN PROCESA ESPECTRO ACUMULADO
        if line.startswith("PICO "):
            # Si tenemos datos acumulados, procesarlos como espectro completo
            if len(self.freqs_tmp) > 2:
                self.freqs = list(self.freqs_tmp)
                self.mags = list(self.mags_tmp)

                # Guardar en historial de sesión
                self.session_spectra.append(
                    {
                        "timestamp": datetime.now(),
                        "freqs": self.freqs.copy(),
                        "mags": self.mags.copy(),
                        "damage_index": self.damage_index,
                        "estado": self.estado_di,
                    }
                )
                self.freqs_tmp = []
                self.mags_tmp = []
                self.picos_con_snr.clear()  # Limpiar picos viejos

            # Procesar el pico
            try:
                # Ejemplo: "PICO 1: 3.45 Hz mag=0.00123"
                parts = line.split(":")
                data = parts[1].split()  # Divide por espacios

                freq = float(data[0])  # Toma "3.45"

                # data[1] es "Hz", el valor de magnitud está en data[2] que es "mag=0.00123"
                mag_part = data[2].split("=")[1]  # Toma lo que está después del "="
                mag = float(mag_part)

                self.firmware_peaks.append((freq, mag))
            except Exception as e:
                pass
            return

        # ── INFORMACIÓN DEL ALGORITMO MEJORADO DE PICOS ──
        # Ejemplo: "[P] Candidatos=15, Aceptados=3, mag_max=0.000543"
        if "[P] Candidatos=" in line and "Aceptados=" in line:
            try:
                # Parsear candidatos
                start = line.find("Candidatos=") + len("Candidatos=")
                end = line.find(",", start)
                self.n_candidatos = int(line[start:end].strip())

                # Parsear aceptados
                start = line.find("Aceptados=") + len("Aceptados=")
                end = line.find(",", start)
                self.n_picos_aceptados = int(line[start:end].strip())

                # Parsear mag_max
                start = line.find("mag_max=") + len("mag_max=")
                mag_max_str = line[start:].strip()
                self.mag_max_espectro = float(mag_max_str)
            except Exception as e:
                pass
            return

        # ── INFORMACIÓN DE TIEMPO DE DETECCIÓN ──
        # Ejemplo: "[P] Detección completada: 3 picos aceptados en 45 ms"
        if "[P] Detección completada:" in line and "ms" in line:
            try:
                start = line.rfind(" ") - 2
                end = line.rfind(" ms")
                if start > 0 and end > start:
                    self.tiempo_deteccion_ms = int(line[start:end].strip())
            except Exception as e:
                pass
            return

        # ── CANDIDATOS INDIVIDUALES CON SNR ──
        # Ejemplo: "[P]   candidato 3: k=127 mag=0.000345 snr=2.34"
        if "[P]   candidato " in line and "snr=" in line:
            try:
                # Parsear frecuencia (convertida desde k)
                k_start = line.find("k=") + 2
                k_end = line.find(" ", k_start)
                k = int(line[k_start:k_end].strip())

                # Parsear magnitud
                mag_start = line.find("mag=") + 4
                mag_end = line.find(" ", mag_start)
                mag = float(line[mag_start:mag_end].strip())

                # Parsear SNR
                snr_start = line.find("snr=") + 4
                snr_str = line[snr_start:].strip()
                snr = float(snr_str)

                # Convertir k a frecuencia (en Hz)
                # freq = k * fs / (2 * N_2), con fs=100, N_2=256
                freq = k * 100.0 / (2 * 256)

                # Guardar pico con SNR para visualización
                self.picos_con_snr.append((freq, mag, snr))

            except Exception as e:
                pass
            return

        # 5. Calibración - TAMBIÉN PROCESA ESPECTRO ACUMULADO
        if line.startswith("[CALIB]"):
            # Si tenemos datos acumulados, procesarlos como espectro completo
            if len(self.freqs_tmp) > 2:
                self.freqs = list(self.freqs_tmp)
                self.mags = list(self.mags_tmp)

                # Guardar en historial de sesión
                self.session_spectra.append(
                    {
                        "timestamp": datetime.now(),
                        "freqs": self.freqs.copy(),
                        "mags": self.mags.copy(),
                        "damage_index": self.damage_index,
                        "estado": self.estado_di,
                    }
                )
                self.freqs_tmp = []
                self.mags_tmp = []
                self.picos_con_snr.clear()  # Limpiar picos viejos

            if "Medicion" in line:
                try:
                    parts = line.split()
                    idx = parts.index("Medicion")
                    self.mediciones_calib = int(parts[idx + 1])
                except:
                    pass

            elif "CALIBRADO" in line:
                self.calibrado = True
                self.mediciones_calib = 5
            return

        # =========================
        # DAMAGE INDEX
        # =========================
        if line.startswith("DI:"):
            try:
                parts = line.split()

                di_str = parts[0].replace("DI:", "")
                estado_str = parts[1].replace("Estado:", "")

                self.damage_index = float(di_str)
                self.estado_di = int(estado_str)

            except:
                pass

            return

        # =========================
        # DATOS DE ESPECTRO (Sin marcadores explícitos)
        # Detectar patrón: número,número
        # =========================
        line_clean = line.strip()
        if (
            "," in line_clean
            and not line_clean.startswith("[")
            and not line_clean.startswith("(")
        ):
            try:
                parts = line_clean.split(",")
                if len(parts) == 2:
                    f = float(parts[0].strip())
                    m = float(parts[1].strip())

                    # Validar que sean valores razonables (freq > 0, mag > 0)
                    if f >= 0 and m >= 0:
                        self.freqs_tmp.append(f)
                        self.mags_tmp.append(m)

            except ValueError:
                pass

        # =========================
        # MARCADORES EXPLÍCITOS (por si el firmware después los agrega)
        # =========================
        if line.strip() == "ESPECTRO_START":
            self.freqs_tmp = []
            self.mags_tmp = []
            return

        if line.strip() == "ESPECTRO_END":
            if len(self.freqs_tmp) > 2:
                self.freqs = list(self.freqs_tmp)
                self.mags = list(self.mags_tmp)

                # Guardar en historial de sesión
                self.session_spectra.append(
                    {
                        "timestamp": datetime.now(),
                        "freqs": self.freqs.copy(),
                        "mags": self.mags.copy(),
                        "damage_index": self.damage_index,
                        "estado": self.estado_di,
                    }
                )

            self.firmware_peaks.clear()  # Limpiar picos después de procesar espectro
            self.picos_con_snr.clear()  # Limpiar picos con SNR también
            self.freqs_tmp = []
            self.mags_tmp = []
            return

        # =========================
        # DAMAGE INDEX
        # =========================
        if line.startswith("DI:"):
            try:
                parts = line.split()

                di_str = parts[0].replace("DI:", "")
                estado_str = parts[1].replace("Estado:", "")

                self.damage_index = float(di_str)
                self.estado_di = int(estado_str)

            except:
                pass

            return

        # =========================
        # CALIBRACION
        # =========================
        if line.startswith("[CALIB]"):

            if "Medicion" in line:
                try:
                    parts = line.split()
                    idx = parts.index("Medicion")
                    self.mediciones_calib = int(parts[idx + 1])
                except:
                    pass

            elif "CALIBRADO" in line:
                self.calibrado = True
                self.mediciones_calib = 5

    # =========================================================
    # LABELS
    # =========================================================
    def update_health_labels(self):
        di_percent = self.damage_index * 100

        self.lbl_di.setText(f"DI: {di_percent:.2f}%")

        if not self.calibrado:
            self.lbl_estado.setText("SIN CALIBRAR")
            self.lbl_estado.setStyleSheet("color: #95A5A6;")

        elif self.estado_di == 0:
            self.lbl_estado.setText("✓ SANO")
            self.lbl_estado.setStyleSheet("color: #2ECC71;")

        elif self.estado_di == 1:
            self.lbl_estado.setText("⚠ VIGILAR")
            self.lbl_estado.setStyleSheet("color: #F39C12;")

        else:
            self.lbl_estado.setText("🚨 ALERTA")
            self.lbl_estado.setStyleSheet("color: #E74C3C;")

        if not self.calibrado:
            self.lbl_calib.setText(f"Calibración: {self.mediciones_calib}/5")
        else:
            self.lbl_calib.setText("✓ Calibrado")
            self.lbl_calib.setStyleSheet("color: #2ECC71;")

        # Actualizar información del algoritmo mejorado
        if self.n_candidatos > 0:
            self.lbl_candidatos.setText(f"Candidatos: {self.n_candidatos}")
        else:
            self.lbl_candidatos.setText("Candidatos: —")

        if self.n_picos_aceptados > 0:
            self.lbl_picos_aceptados.setText(f"Aceptados: {self.n_picos_aceptados}")
        else:
            self.lbl_picos_aceptados.setText("Aceptados: —")

        if self.mag_max_espectro > 0:
            self.lbl_mag_max.setText(f"Mag Max: {self.mag_max_espectro:.6f}")
        else:
            self.lbl_mag_max.setText("Mag Max: —")

        if self.tiempo_deteccion_ms > 0:
            self.lbl_tiempo_deteccion.setText(
                f"T Detección: {self.tiempo_deteccion_ms} ms"
            )
        else:
            self.lbl_tiempo_deteccion.setText("T Detección: —")

        # Actualizar label de picos con SNR
        if self.picos_con_snr:
            picos_str = " | ".join(
                [
                    f"{f:.1f}Hz(SNR:{snr:.1f})"
                    for f, m, snr in sorted(self.picos_con_snr, key=lambda x: x[0])
                ]
            )
            self.lbl_picos_snr.setText(f"Picos (SNR): {picos_str}")
        elif self.firmware_peaks:
            picos_str = " - ".join(
                [
                    f"{f:.1f} Hz"
                    for f, m in sorted(self.firmware_peaks, key=lambda x: x[0])
                ]
            )
            self.lbl_picos.setText(f"Picos: {picos_str}")
        else:
            self.lbl_picos.setText("Picos: —")
            self.lbl_picos_snr.setText("Picos (SNR): —")

    # =========================================================
    # GRAFICO
    # =========================================================
    def update_plot(self):
        ax = self.canvas.ax
        ax_raw = self.canvas.ax_raw

        # --- Gráfico de Osciloscopio RAW ---
        ax_raw.clear()
        if self.raw_x:
            ax_raw.plot(list(self.raw_x), color="#E74C3C", label="X", linewidth=1)
            ax_raw.plot(list(self.raw_y), color="#2ECC71", label="Y", linewidth=1)
            ax_raw.plot(list(self.raw_z), color="#3498DB", label="Z", linewidth=1)

        ax_raw.set_ylabel("Aceleración (g)", color=self.color_text_light, fontsize=9)
        ax_raw.set_ylim([-2, 2])  # Rango típico para el LIS3DH
        ax_raw.grid(True, alpha=0.2)
        ax_raw.tick_params(labelsize=8, colors=self.color_text_light)
        ax_raw.legend(loc="upper right", fontsize=8)

        # --- Gráfico de Espectro FFT ---
        ax.clear()
        if self.freqs:
            ax.plot(self.freqs, self.mags, color=self.color_accent, linewidth=2)
            ax.fill_between(self.freqs, self.mags, alpha=0.2, color=self.color_accent)

            # Dibujar línea de magnitud máxima para referencia
            if self.mag_max_espectro > 0:
                ax.axhline(
                    y=self.mag_max_espectro,
                    color="#95A5A6",
                    linestyle=":",
                    alpha=0.3,
                    linewidth=1,
                )

            # Dibujar picos con información mejorada
            if self.picos_con_snr:
                # Dibujar picos con SNR (información del algoritmo mejorado)
                for f, m, snr in self.picos_con_snr:
                    ax.axvline(
                        x=f, color="#2ECC71", linestyle="--", alpha=0.6, linewidth=1.5
                    )
                    ax.annotate(
                        f"{f:.2f}Hz\nSNR:{snr:.1f}",
                        (f, m),
                        color="white",
                        fontsize=7,
                        bbox=dict(
                            facecolor="#2ECC71", alpha=0.7, edgecolor="none", pad=2
                        ),
                        xytext=(0, 10),
                        textcoords="offset points",
                        ha="center",
                    )
            elif self.firmware_peaks:
                # Fallback: dibujar picos sin SNR (información del firmware)
                for f, m in self.firmware_peaks:
                    ax.axvline(
                        x=f, color="#E74C3C", linestyle="--", alpha=0.5, linewidth=1
                    )
                    ax.annotate(
                        f"{f:.2f}Hz",
                        (f, m),
                        color="white",
                        fontsize=8,
                        bbox=dict(facecolor="#E74C3C", alpha=0.6, edgecolor="none"),
                    )

        # Títulos de estado según el firmware
        if self.is_warming_up:
            title = "ESPECTRO - ESTABILIZANDO FILTRO HP..."
            title_color = "#3498DB"
        elif not self.calibrado:
            title = f"ESPECTRO - CALIBRANDO ({self.mediciones_calib}/5)"
            title_color = "#F39C12"
        else:
            title = "ESPECTRO DE FRECUENCIA (FFT)"
            title_color = self.color_text_light

        ax.set_title(title, fontsize=11, fontweight="bold", color=title_color)

        # Debug: actualizar label de estado de espectro
        spectra_count = len(self.session_spectra)
        freq_count = len(self.freqs)
        di_display = f"{self.damage_index*100:.2f}%" if self.damage_index > 0 else "—"
        self.lbl_spectrum_debug.setText(
            f"Espectros: {spectra_count} | Puntos actuales: {freq_count} | DI: {di_display} | Estado: {'Calibrado' if self.calibrado else 'Calibrando'}"
        )
        ax.set_xlabel("Frecuencia (Hz)", color=self.color_text_light, fontsize=9)
        ax.set_ylabel("Magnitud (g)", color=self.color_text_light, fontsize=9)
        ax.set_xlim([0, 20])
        ax.grid(True, alpha=0.2)
        ax.tick_params(labelsize=8, colors=self.color_text_light)

        self.canvas.draw_idle()

    # =========================================================
    # CSV
    # =========================================================
    def save_current_spectrum(self):
        if not self.freqs:
            QMessageBox.warning(
                self, "Sin datos", "No hay espectro actual para guardar"
            )
            return

        filename, _ = QFileDialog.getSaveFileName(
            self,
            "Guardar espectro",
            f"spectrum_{datetime.now().strftime('%Y%m%d_%H%M%S')}.csv",
            "CSV Files (*.csv)",
        )

        if not filename:
            return

        try:
            with open(filename, "w", newline="") as file:
                writer = csv.writer(file)

                writer.writerow(
                    [
                        "timestamp",
                        "frequency_hz",
                        "magnitude_g",
                        "damage_index",
                        "estado",
                    ]
                )

                timestamp = datetime.now().isoformat()

                for f, m in zip(self.freqs, self.mags):
                    writer.writerow(
                        [
                            timestamp,
                            f,
                            m,
                            self.damage_index,
                            self.estado_di,
                        ]
                    )

            QMessageBox.information(self, "Guardado", "Espectro guardado correctamente")

        except Exception as e:
            QMessageBox.critical(self, "Error", str(e))

    def save_session_spectra(self):
        if not self.session_spectra:
            QMessageBox.warning(self, "Sin datos", "No hay espectros en la sesión")
            return

        filename, _ = QFileDialog.getSaveFileName(
            self,
            "Guardar sesión",
            f"session_{datetime.now().strftime('%Y%m%d_%H%M%S')}.csv",
            "CSV Files (*.csv)",
        )

        if not filename:
            return

        try:
            with open(filename, "w", newline="") as file:
                writer = csv.writer(file)

                writer.writerow(
                    [
                        "spectrum_id",
                        "timestamp",
                        "frequency_hz",
                        "magnitude_g",
                        "damage_index",
                        "estado",
                    ]
                )

                for idx, spectrum in enumerate(self.session_spectra):

                    timestamp = spectrum["timestamp"].isoformat()

                    for f, m in zip(spectrum["freqs"], spectrum["mags"]):
                        writer.writerow(
                            [
                                idx,
                                timestamp,
                                f,
                                m,
                                spectrum["damage_index"],
                                spectrum["estado"],
                            ]
                        )

            QMessageBox.information(self, "Guardado", "Sesión exportada correctamente")

        except Exception as e:
            QMessageBox.critical(self, "Error", str(e))

    def clear_session(self):
        # Limpiar historial de sesión
        self.session_spectra.clear()

        # Limpiar espectros actuales
        self.freqs = []
        self.mags = []
        self.freqs_tmp = []
        self.mags_tmp = []

        # Limpiar datos crudos
        self.raw_x.clear()
        self.raw_y.clear()
        self.raw_z.clear()

        # Limpiar picos del firmware
        self.firmware_peaks.clear()
        self.picos_con_snr.clear()
        self.firmware_peaks.clear()

        # Resetear información del algoritmo mejorado
        self.n_candidatos = 0
        self.n_picos_aceptados = 0
        self.mag_max_espectro = 0.0
        self.tiempo_deteccion_ms = 0

        # Resetear salud estructural
        self.damage_index = 0.0
        self.estado_di = 0
        self.calibrado = False
        self.mediciones_calib = 0

        # Resetear labels de DI
        self.lbl_di.setText("DI: —")
        self.lbl_estado.setText("SIN CALIBRAR")
        self.lbl_estado.setStyleSheet("color: #95A5A6;")
        self.lbl_calib.setText("Pendiente")
        self.lbl_picos.setText("Picos: —")
        self.lbl_picos_snr.setText("Picos (SNR): —")
        self.lbl_candidatos.setText("Candidatos: —")
        self.lbl_picos_aceptados.setText("Aceptados: —")
        self.lbl_mag_max.setText("Mag Max: —")
        self.lbl_tiempo_deteccion.setText("T Detección: —")

        QMessageBox.information(self, "Sesión", "Historial y datos limpiados")

    # =========================================================
    # CIERRE
    # =========================================================
    def closeEvent(self, event):
        self.reconnect_timer.stop()
        try:
            if self.ser and self.ser.is_open:
                self.ser.close()
        except:
            pass

        event.accept()


# =============================================================
# MAIN
# =============================================================
if __name__ == "__main__":
    app = QApplication(sys.argv)

    window = SismografoApp()
    window.show()

    sys.exit(app.exec())
