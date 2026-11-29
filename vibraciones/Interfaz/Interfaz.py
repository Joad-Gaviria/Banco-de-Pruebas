"""Visualizador USB de aceleración triaxial para Atlas X."""

from collections import deque
from datetime import datetime, timezone
from math import ceil, floor, isfinite, log10
from pathlib import Path
import sys
from time import perf_counter, time_ns
from typing import NamedTuple

from sesion_local import CARPETA, CopiaSesion

try:
    from procesamiento import ProcesamientoPestana
except Exception:  # numpy/scipy/matplotlib no instalados
    ProcesamientoPestana = None

import serial
from serial.tools import list_ports
from PyQt6.QtCore import QPointF, QRectF, Qt, QTimer
from PyQt6.QtGui import QColor, QFont, QIcon, QPainter, QPainterPath, QPen, QPixmap
from PyQt6.QtWidgets import (
    QApplication,
    QCheckBox,
    QComboBox,
    QFrame,
    QHBoxLayout,
    QLabel,
    QMainWindow,
    QPushButton,
    QSizePolicy,
    QTabWidget,
    QVBoxLayout,
    QWidget,
)

VENTANA_S = 10
BAUDIOS = 115200
MODULO_U32 = 2**32
EPOCH_2000 = 946684800
EPOCH_2100 = 4102444800
LOGOS = Path(__file__).resolve().parent / "Logo"
FONDO = "#101d2a"
SUPERFICIE = "#142637"
GRAFICA = "#112231"
LINEA = "#2a4255"
TEXTO = "#f3f0e7"
SECUNDARIO = "#a8bbc7"
ORO = "#e2bd7e"
EJES = (("X", "#82d4fa"), ("Y", "#f3c780"), ("Z", "#9de2bd"))

ESTILO = f"""
QMainWindow, QWidget#principal {{ background: {FONDO}; color: {TEXTO}; }}
QLabel, QCheckBox {{ color: {TEXTO}; background: transparent; }}
QLabel[muted="true"] {{ color: {SECUNDARIO}; }}
QFrame#consola {{ background: {SUPERFICIE}; border: 1px solid {LINEA}; border-radius: 8px; }}
QComboBox, QPushButton {{
    color: {TEXTO}; background: #1b3143; border: 1px solid #3e576a;
    border-radius: 5px; padding: 5px 12px; min-height: 25px;
}}
QCheckBox::indicator {{ width: 13px; height: 13px; border: 1px solid {SECUNDARIO}; border-radius: 3px; background: {GRAFICA}; }}
QCheckBox::indicator:checked {{ background: {ORO}; border-color: {ORO}; }}
QComboBox::drop-down {{ width: 22px; }}
QComboBox QAbstractItemView {{ color: {TEXTO}; background: #1b3143; selection-background-color: #355167; }}
QPushButton:hover:enabled {{ background: #294256; }}
QPushButton#conexion {{ color: #172631; background: {ORO}; border-color: {ORO}; font-weight: 700; }}
QPushButton#conexion:hover:enabled {{ background: #f0cd91; }}
QPushButton:disabled, QComboBox:disabled {{ color: #8d9da7; background: #172a3a; border-color: {LINEA}; }}
QPushButton:focus, QComboBox:focus, QCheckBox:focus {{ border: 2px solid #a1d9f3; }}
QTabWidget::pane {{ background: {FONDO}; border: none; }}
QTabBar::tab {{ color: {SECUNDARIO}; background: transparent; padding: 8px 18px; border-bottom: 2px solid transparent; font-weight: 600; }}
QTabBar::tab:selected {{ color: {ORO}; border-bottom: 2px solid {ORO}; }}
QTabBar::tab:hover {{ color: {TEXTO}; }}
QListWidget {{ color: {TEXTO}; background: {SUPERFICIE}; border: 1px solid {LINEA}; border-radius: 6px; }}
QListWidget::item {{ padding: 5px 8px; }}
QListWidget::item:selected {{ background: #355167; color: {TEXTO}; }}
QTableWidget {{ color: {TEXTO}; background: {SUPERFICIE}; border: 1px solid {LINEA}; border-radius: 6px; gridline-color: {LINEA}; }}
QHeaderView::section {{ color: {TEXTO}; background: #1b3143; border: 1px solid {LINEA}; padding: 4px 8px; }}
QLineEdit {{ color: {TEXTO}; background: #1b3143; border: 1px solid #3e576a; border-radius: 5px; padding: 4px 8px; }}
"""


def etiqueta(texto, puntos=10, *, fuerte=False, tenue=False):
    widget = QLabel(texto)
    fuente = QFont("Segoe UI", puntos)
    fuente.setBold(fuerte)
    widget.setFont(fuente)
    if tenue:
        widget.setProperty("muted", True)
    return widget


class Lectura(NamedTuple):
    ejes: tuple[float, float, float]
    numero: int | None = None
    tick_ms: int | None = None
    utc_ms: int | None = None


def interpretar_linea(linea):
    """Devuelve una muestra o los datos anunciados por el firmware."""
    if linea.startswith(b"RAW,"):
        campos = linea.split(b",")
        if len(campos) not in (4, 7):
            return None
        try:
            x, y, z = (float(campo) for campo in campos[1:4])
        except ValueError:
            return None
        ejes = (x, y, z)
        if not all(isfinite(valor) and abs(valor) <= 2.1 for valor in ejes):
            return None
        if len(campos) == 4:
            return Lectura(ejes)

        secuencia, tick, utc = campos[4:]
        if any(
            not campo.isdigit() or len(campo) > 10 or int(campo) >= MODULO_U32
            for campo in (secuencia, tick)
        ):
            return None
        utc_ms = None
        if utc:
            segundos, separador, milis = utc.partition(b".")
            if (
                not separador
                or not segundos.isdigit()
                or not milis.isdigit()
                or len(segundos) not in (9, 10)
                or len(milis) != 3
                or not EPOCH_2000 <= int(segundos) < EPOCH_2100
            ):
                return None
            utc_ms = int(segundos) * 1000 + int(milis)
        return Lectura(ejes, int(secuencia), int(tick), utc_ms)

    if linea.startswith(b"[BOOT] fw=BANCO_PRUEBAS "):
        campos = dict(
            palabra.split("=", 1)
            for palabra in linea.decode("ascii", errors="replace").split()
            if "=" in palabra
        )
        return campos

    return None


class Grafica(QWidget):
    def __init__(self, muestras):
        super().__init__()
        self.muestras = muestras
        self.ultimo_t = 0.0
        self.reloj_dispositivo = False
        self.escala_fija = False
        self.setMinimumHeight(315)
        self.setSizePolicy(QSizePolicy.Policy.Expanding, QSizePolicy.Policy.Expanding)
        self.setAccessibleName(
            "Tres gráficas de aceleración en g, con una escala de tiempo compartida"
        )

    def paintEvent(self, evento):
        pintor = QPainter(self)
        pintor.setRenderHint(QPainter.RenderHint.Antialiasing)
        pintor.setPen(QPen(QColor(LINEA), 1))
        pintor.setBrush(QColor(GRAFICA))
        pintor.drawRoundedRect(QRectF(self.rect()).adjusted(0.5, 0.5, -0.5, -0.5), 8, 8)

        izquierda, derecha = 74, self.width() - 143
        inicio = max(0.0, self.ultimo_t - VENTANA_S)
        alto = (self.height() - 58) / 3
        muestras = list(self.muestras)
        for eje, (nombre, color) in enumerate(EJES):
            area = QRectF(izquierda, 17 + eje * alto, derecha - izquierda, alto - 15)
            self.dibujar_eje(pintor, area, inicio, muestras, eje, nombre, color)

        etiqueta_tiempo = (
            "Tiempo desde la primera lectura · reloj del STM32 (s)"
            if self.reloj_dispositivo
            else "Tiempo desde la conexión · recepción en el PC (s)"
        )
        self.rotulo(
            pintor,
            QRectF(izquierda, self.height() - 27, derecha - izquierda, 21),
            etiqueta_tiempo,
            SECUNDARIO,
            alinear=Qt.AlignmentFlag.AlignCenter,
        )
        if not muestras:
            self.rotulo(
                pintor,
                QRectF(izquierda, 20, derecha - izquierda, self.height() - 64),
                "A la espera de lecturas del STM32",
                TEXTO,
                12,
                alinear=Qt.AlignmentFlag.AlignCenter,
            )

    @staticmethod
    def rotulo(
        pintor,
        area,
        texto,
        color,
        puntos=9,
        alinear=Qt.AlignmentFlag.AlignLeft,
        fuerte=False,
    ):
        fuente = QFont("Segoe UI", puntos)
        fuente.setBold(fuerte)
        pintor.setFont(fuente)
        pintor.setPen(QColor(color))
        pintor.drawText(area, int(alinear | Qt.AlignmentFlag.AlignVCenter), texto)

    def dibujar_eje(self, pintor, area, inicio, muestras, eje, nombre, color):
        valores = [muestra[eje + 1] for muestra in muestras]
        if self.escala_fija or not valores:
            minimo, maximo = -2.0, 2.0
        else:
            bajo, alto = min(valores), max(valores)
            margen = max((alto - bajo) * 0.12, 0.035)
            paso = 10 ** floor(log10((alto - bajo + 2 * margen) / 2))
            minimo = floor((bajo - margen) / paso) * paso
            maximo = ceil((alto + margen) / paso) * paso

        for fraccion in (0, 0.5, 1):
            y = area.top() + fraccion * area.height()
            nivel = maximo - fraccion * (maximo - minimo)
            pintor.setPen(QPen(QColor(LINEA), 1))
            pintor.drawLine(QPointF(area.left(), y), QPointF(area.right(), y))
            texto = f"{nivel:.2f}" if abs(nivel) >= 0.005 else "0.00"
            self.rotulo(
                pintor,
                QRectF(7, y - 9, area.left() - 16, 18),
                texto,
                SECUNDARIO,
                alinear=Qt.AlignmentFlag.AlignRight,
            )

        primer_tick = ceil(inicio / 2) * 2
        for tiempo in range(primer_tick, floor(inicio + VENTANA_S) + 1, 2):
            x = area.left() + (tiempo - inicio) * area.width() / VENTANA_S
            pintor.setPen(QPen(QColor(LINEA), 1))
            pintor.drawLine(QPointF(x, area.top()), QPointF(x, area.bottom()))
            if eje == 2:
                self.rotulo(
                    pintor,
                    QRectF(x - 15, area.bottom() + 3, 30, 18),
                    str(tiempo),
                    SECUNDARIO,
                    alinear=Qt.AlignmentFlag.AlignCenter,
                )

        self.rotulo(
            pintor,
            QRectF(area.right() + 18, area.center().y() - 24, 112, 18),
            f"Eje {nombre}",
            color,
            10,
            fuerte=True,
        )
        nivel_actual = f"{valores[-1]:+.3f} g" if valores else "— g"
        self.rotulo(
            pintor,
            QRectF(area.right() + 18, area.center().y() - 3, 112, 23),
            nivel_actual,
            TEXTO,
            14,
            fuerte=True,
        )

        pintor.save()
        pintor.setClipRect(area.adjusted(0, -1, 0, 1))
        pintor.setPen(QPen(QColor(color), 1.4))
        trazo = QPainterPath()
        anterior = None
        for muestra, valor in zip(muestras, valores):
            t = muestra[0]
            x = area.left() + (t - inicio) * area.width() / VENTANA_S
            y = area.bottom() - (valor - minimo) * area.height() / (maximo - minimo)
            punto = QPointF(x, y)
            if anterior is None or t - anterior > 0.15:
                trazo.moveTo(punto)
                pintor.drawPoint(punto)
            else:
                trazo.lineTo(punto)
            anterior = t
        pintor.drawPath(trazo)
        pintor.restore()


class BancoPruebas(QMainWindow):
    def __init__(self):
        super().__init__()
        self.puerto = None
        self.pendiente = b""
        self.muestras = deque(maxlen=4096)
        self.numero = 0
        self.invalidas = 0
        self.inicio = 0.0
        self.reiniciar_reloj()
        self.setWindowTitle("Atlas X | Banco de pruebas")
        self.setWindowIcon(QIcon(str(LOGOS / "atlas-x-marca.png")))
        self.setMinimumSize(710, 625)
        self.resize(1100, 735)

        principal = QWidget(objectName="principal")
        self.setCentralWidget(principal)
        raiz = QVBoxLayout(principal)
        raiz.setContentsMargins(0, 0, 0, 0)
        raiz.setSpacing(0)

        pestanas = QTabWidget()
        raiz.addWidget(pestanas)

        visualizacion = QWidget(objectName="principal")
        diseno = QVBoxLayout(visualizacion)
        diseno.setContentsMargins(24, 19, 24, 17)
        diseno.setSpacing(13)
        pestanas.addTab(visualizacion, "Visualización y grabación")
        pestanas.addTab(self._pestana_procesamiento(), "Procesamiento")

        cabecera = QHBoxLayout()
        cabecera.setSpacing(20)
        marca = QLabel()
        marca.setAccessibleName("Atlas X")
        imagen = QPixmap(str(LOGOS / "atlas-x-horizontal.png"))
        marca.setPixmap(
            imagen.scaled(
                162,
                38,
                Qt.AspectRatioMode.KeepAspectRatio,
                Qt.TransformationMode.SmoothTransformation,
            )
        )
        cabecera.addWidget(marca)
        cabecera.addWidget(etiqueta("Banco de pruebas", 23, fuerte=True))
        cabecera.addStretch()
        self.estado = etiqueta("●  Desconectado", 10, fuerte=True)
        cabecera.addWidget(self.estado)
        diseno.addLayout(cabecera)

        consola = QFrame(objectName="consola")
        controles = QHBoxLayout(consola)
        controles.setContentsMargins(13, 8, 13, 8)
        controles.setSpacing(9)
        puerto_lbl = etiqueta("Puerto USB", fuerte=True)
        controles.addWidget(puerto_lbl)
        self.puertos = QComboBox()
        self.puertos.setAccessibleName("Puerto USB")
        self.puertos.setMinimumWidth(100)
        puerto_lbl.setBuddy(self.puertos)
        controles.addWidget(self.puertos)
        self.buscar = QPushButton("Actualizar")
        self.buscar.clicked.connect(self.actualizar_puertos)
        controles.addWidget(self.buscar)
        self.conexion = QPushButton("Conectar", objectName="conexion")
        self.conexion.clicked.connect(self.alternar_conexion)
        controles.addWidget(self.conexion)
        controles.addStretch()
        self.sensor = etiqueta("Sensor: —", tenue=True)
        controles.addWidget(self.sensor)
        diseno.addWidget(consola)

        sesion = QFrame(objectName="consola")
        controles_sd = QHBoxLayout(sesion)
        controles_sd.setContentsMargins(13, 8, 13, 8)
        controles_sd.setSpacing(9)
        self.grabar = QPushButton("Iniciar sesión")
        self.grabar.setEnabled(False)
        self.grabar.clicked.connect(self.alternar_sesion)
        controles_sd.addWidget(self.grabar)
        controles_sd.addStretch()
        self.estado_sd = etiqueta("Conecta el STM32", tenue=True)
        controles_sd.addWidget(self.estado_sd)
        diseno.addWidget(sesion)
        self.estado_copia = etiqueta("Copia PC · Guardado automático", tenue=True)
        self.estado_copia.setToolTip(str(CARPETA))
        diseno.addWidget(self.estado_copia)
        self.sd_disponible = False
        self.sesion = None
        self.copia = None
        self.orden_pendiente = None
        self.espera_sd = QTimer(self, singleShot=True)
        self.espera_sd.timeout.connect(self.expirar_sd)

        barra_grafica = QHBoxLayout()
        barra_grafica.addWidget(etiqueta("Aceleración triaxial", 13, fuerte=True))
        barra_grafica.addStretch()
        barra_grafica.addWidget(etiqueta(f"Últimos {VENTANA_S} s", tenue=True))
        escala = QCheckBox("Fijar escala ±2 g")
        escala.toggled.connect(self.cambiar_escala)
        barra_grafica.addSpacing(8)
        barra_grafica.addWidget(escala)
        diseno.addLayout(barra_grafica)

        self.grafica = Grafica(self.muestras)
        diseno.addWidget(self.grafica, 1)
        self.resumen = etiqueta("Selecciona el puerto y pulsa Conectar.", tenue=True)
        self.resumen.setWordWrap(True)
        diseno.addWidget(self.resumen)

        self.receptor = QTimer(self, interval=8)
        self.receptor.timeout.connect(self.leer_puerto)
        self.refresco = QTimer(self, interval=40)
        self.refresco.timeout.connect(self.refrescar)
        self.actualizar_puertos()

    def _pestana_procesamiento(self):
        if ProcesamientoPestana is not None:
            return ProcesamientoPestana()
        aviso = QLabel(
            "La pestaña de procesamiento necesita numpy, scipy y matplotlib.\n"
            "Instálalos con: pip install numpy scipy matplotlib"
        )
        aviso.setAlignment(Qt.AlignmentFlag.AlignCenter)
        aviso.setWordWrap(True)
        contenedor = QWidget()
        layout = QVBoxLayout(contenedor)
        layout.addWidget(aviso)
        return contenedor

    def actualizar_puertos(self):
        seleccionado = self.puertos.currentData()
        self.puertos.clear()
        for puerto in sorted(list_ports.comports()):
            descripcion = puerto.description
            etiqueta_puerto = puerto.device
            if descripcion and descripcion != "n/a" and descripcion != puerto.device:
                self.puertos.addItem(etiqueta_puerto, puerto.device)
                self.puertos.setItemData(
                    self.puertos.count() - 1, descripcion, Qt.ItemDataRole.ToolTipRole
                )
            else:
                self.puertos.addItem(etiqueta_puerto, puerto.device)
        if self.puertos.count() == 0:
            self.puertos.addItem("Sin puertos", None)
            self.resumen.setText("Conecta el STM32 por USB y pulsa Actualizar.")
        else:
            previo = self.puertos.findData(seleccionado)
            if previo >= 0:
                self.puertos.setCurrentIndex(previo)
            self.resumen.setText("Selecciona el puerto y pulsa Conectar.")
        self.conexion.setEnabled(self.puertos.currentData() is not None)

    def cambiar_escala(self, fija):
        self.grafica.escala_fija = fija
        self.grafica.update()

    def alternar_conexion(self):
        if self.puerto is not None:
            self.cerrar_puerto()
            return

        nombre = self.puertos.currentData()
        if not nombre:
            return
        try:
            self.puerto = serial.Serial(nombre, BAUDIOS, timeout=0, write_timeout=0.2)
        except (serial.SerialException, OSError) as error:
            self.resumen.setText(
                f"No se pudo abrir {nombre}. Cierra cualquier terminal que lo esté usando y vuelve a conectar. ({error})"
            )
            return

        self.pendiente = b""
        self.muestras.clear()
        self.numero = self.invalidas = 0
        self.grafica.ultimo_t = 0.0
        self.grafica.reloj_dispositivo = False
        self.reiniciar_reloj()
        self.inicio = perf_counter()
        self.sensor.setText("Sensor: —")
        self.estado.setText(f"●  Conectado a {nombre}")
        self.estado.setStyleSheet(f"color: {EJES[2][1]};")
        self.conexion.setText("Desconectar")
        self.puertos.setEnabled(False)
        self.buscar.setEnabled(False)
        self.estado_sd.setText("microSD · Consultando placa…")
        try:
            self.puerto.write(b"CMD:ESTADO\n")
        except (serial.SerialException, OSError):
            # El STM32 puede seguir enviando aunque no responda a la consulta.
            pass
        self.receptor.start()
        self.refresco.start()
        self.refrescar()

    def leer_puerto(self):
        try:
            disponibles = self.puerto.in_waiting
            if disponibles:
                self.procesar_bytes(
                    self.puerto.read(min(disponibles, 65536)),
                    perf_counter() - self.inicio,
                )
        except (serial.SerialException, OSError) as error:
            self.cerrar_puerto(
                f"Se perdió la conexión USB. Vuelve a conectar el STM32. ({error})"
            )

    def procesar_bytes(self, datos, momento):
        *lineas, self.pendiente = (self.pendiente + datos).split(b"\n")
        for linea in lineas:
            linea = linea.strip()
            if linea.startswith(b"SD,"):
                self.procesar_estado_sd(linea)
                continue
            evento = interpretar_linea(linea)
            if isinstance(evento, Lectura):
                self.agregar_lectura(evento, momento)
                if self.copia is not None and evento.numero is not None:
                    try:
                        self.copia.escribir(linea, evento.numero)
                    except (OSError, UnicodeError) as error:
                        self.error_copia(error)
            elif isinstance(evento, dict):
                sensor = {
                    "LIS3DSH": "LIS3DSH",
                    "MPU6050": "MPU6050",
                    "NINGUNO": "No detectado",
                }.get(evento.get("sensor"), "—")
                tasa = evento.get("fs", "")
                nominal = (
                    f" · {tasa} Hz nominales"
                    if tasa.isascii() and tasa.isdecimal()
                    else ""
                )
                self.sensor.setText(f"Sensor: {sensor}{nominal}")
                disponible = evento.get("sd") == "2"
                if disponible != self.sd_disponible or not disponible:
                    self.sd_disponible = disponible
                    self.actualizar_control_sesion()
                    self.estado_sd.setText(
                        "Esperando estado de la sesión…"
                        if disponible
                        else "Firmware anterior · Solo visualización"
                    )
                if evento.get("ts") == "1" and evento.get("rtc") == "sin_hora":
                    self.sincronizar_rtc()
            elif linea.startswith(b"RAW,"):
                self.invalidas += 1

        if len(self.pendiente) > 256:
            self.pendiente = b""

    def actualizar_control_sesion(self):
        self.grabar.setText("Finalizar sesión" if self.sesion else "Iniciar sesión")
        self.grabar.setEnabled(
            self.sd_disponible
            and self.puerto is not None
            and self.orden_pendiente is None
        )

    def alternar_sesion(self):
        if not self.sd_disponible or self.puerto is None or self.orden_pendiente:
            return
        orden = "FINALIZAR" if self.sesion else "INICIAR"
        try:
            self.puerto.write(f"CMD:{orden}\n".encode("ascii"))
        except (serial.SerialException, OSError):
            self.estado_sd.setText("Falló el envío del comando")
            return
        self.orden_pendiente = orden
        self.estado_sd.setText(
            "Abriendo la microSD…" if orden == "INICIAR" else "Cerrando la sesión…"
        )
        self.actualizar_control_sesion()
        self.espera_sd.start(20000)

    def aceptar_sesion(self, nombre):
        if nombre != self.sesion:
            self.cerrar_copia()
            self.sesion = nombre
            self.muestras.clear()
            self.numero = self.invalidas = 0
            self.grafica.ultimo_t = 0.0
            self.grafica.reloj_dispositivo = False
            self.reiniciar_reloj()
            try:
                self.copia = CopiaSesion(nombre)
                self.estado_copia.setText(f"Copia PC · {self.copia.ruta.name}")
                self.estado_copia.setToolTip(str(self.copia.ruta))
            except (OSError, ValueError) as error:
                self.error_copia(error)
        if self.orden_pendiente != "FINALIZAR":
            self.espera_sd.stop()
            self.orden_pendiente = None

    def procesar_estado_sd(self, linea):
        if not self.sd_disponible:
            return
        campos = linea.decode("ascii", errors="replace").split(",")
        estado = campos[1]
        if estado == "activa" and len(campos) == 3:
            self.aceptar_sesion(campos[2])
            if self.orden_pendiente != "FINALIZAR":
                self.estado_sd.setText(f"{campos[2]} · Grabando en microSD")
        elif estado == "activa_sin_sd" and len(campos) == 4:
            self.aceptar_sesion(campos[2])
            self.estado_sd.setText("microSD interrumpida · USB sigue activo")
        elif (
            estado == "fin"
            and len(campos) == 5
            and campos[3].isdigit()
            and len(campos[3]) <= 10
        ):
            nombre, filas, resultado = campos[2], int(campos[3]), campos[4]
            if resultado not in ("ok", "incompleta"):
                return
            if self.sesion == nombre:
                self.cerrar_copia(
                    confirmada=True, filas_sd=filas if resultado == "ok" else None
                )
                self.sesion = None
            self.espera_sd.stop()
            self.orden_pendiente = None
            self.estado_sd.setText(
                f"{nombre} guardado · {filas} lecturas"
                if resultado == "ok"
                else "microSD · Sesión incompleta"
            )
        elif estado == "error" and len(campos) == 3:
            mensajes = {
                "formato": "Usa una tarjeta FAT32",
                "montaje": "No se pudo leer la tarjeta",
                "sin_sensor": "No se detectó acelerómetro",
                "escritura": "No se pudo escribir el archivo",
            }
            self.espera_sd.stop()
            self.orden_pendiente = None
            self.estado_sd.setText(
                "microSD · " + mensajes.get(campos[2], "No se pudo abrir la sesión")
            )
        elif estado == "lista":
            if self.sesion is not None:
                self.cerrar_copia()
                self.sesion = None
            self.espera_sd.stop()
            self.orden_pendiente = None
            self.estado_sd.setText("Lista para iniciar")
        self.actualizar_control_sesion()

    def expirar_sd(self):
        self.orden_pendiente = None
        self.actualizar_control_sesion()
        self.estado_sd.setText("El STM32 aún no confirmó la operación")
        if self.puerto is not None:
            try:
                self.puerto.write(b"CMD:ESTADO\n")
            except (serial.SerialException, OSError):
                pass

    def error_copia(self, error):
        copia, self.copia = self.copia, None
        if copia is not None:
            try:
                copia.cerrar()
            except OSError:
                pass
        self.estado_copia.setText("Copia PC · No se pudo guardar")
        self.estado_copia.setToolTip(str(error))

    def cerrar_copia(self, *, confirmada=False, filas_sd=None):
        copia, self.copia = self.copia, None
        if copia is None:
            return
        try:
            ruta = copia.cerrar(confirmada=confirmada, filas_sd=filas_sd)
        except OSError as error:
            self.error_copia(error)
            return
        self.estado_copia.setText(f"Copia PC · {ruta.name}")
        self.estado_copia.setToolTip(str(ruta))

    def reiniciar_reloj(self):
        self.ultimo_tick = None
        self.ultima_secuencia = None
        self.tiempo_ms = 0
        self.utc_ms = None
        self.saltos = 0
        self.ajuste_enviado = False

    def sincronizar_rtc(self):
        if self.ajuste_enviado or self.puerto is None:
            return
        segundos, ms = divmod(time_ns() // 1_000_000, 1000)
        if not EPOCH_2000 <= segundos < EPOCH_2100:
            return
        self.ajuste_enviado = True
        try:
            self.puerto.write(f"CMD:RTC,{segundos},{ms:03d}\n".encode("ascii"))
        except (serial.SerialException, OSError):
            pass

    def agregar_lectura(self, lectura, recibido):
        if lectura.tick_ms is None:
            if not self.grafica.reloj_dispositivo:
                self.muestras.append((recibido, *lectura.ejes))
                self.numero += 1
            return

        if self.ultimo_tick is None:
            self.muestras.clear()
            self.grafica.reloj_dispositivo = True
        else:
            intervalo = (lectura.tick_ms - self.ultimo_tick) % MODULO_U32
            avance = (lectura.numero - self.ultima_secuencia) % MODULO_U32
            if intervalo >= MODULO_U32 // 2 or avance >= MODULO_U32 // 2:
                # Un reinicio de la placa empieza una nueva escala de tiempo.
                self.muestras.clear()
                self.tiempo_ms = self.saltos = 0
            elif intervalo == 0 or avance == 0:
                self.invalidas += 1
                return
            else:
                self.tiempo_ms += intervalo
                self.saltos += avance - 1

        self.ultimo_tick = lectura.tick_ms
        self.ultima_secuencia = lectura.numero
        self.utc_ms = lectura.utc_ms
        self.muestras.append(
            (
                self.tiempo_ms / 1000,
                *lectura.ejes,
                lectura.numero,
                lectura.tick_ms,
                lectura.utc_ms,
            )
        )
        self.numero += 1

    def refrescar(self):
        if self.copia is not None:
            try:
                self.copia.sincronizar()
            except OSError as error:
                self.error_copia(error)
        tiempo = (
            self.tiempo_ms / 1000
            if self.grafica.reloj_dispositivo
            else perf_counter() - self.inicio
        )
        self.grafica.ultimo_t = tiempo
        while self.muestras and self.muestras[0][0] < tiempo - VENTANA_S:
            self.muestras.popleft()
        if self.numero:
            resumen = f"{self.numero:,} lecturas recibidas".replace(",", " ")
            if self.saltos:
                resumen += f" · {self.saltos} intervalos sin dato"
            if self.invalidas:
                resumen += f" · {self.invalidas} líneas RAW inválidas"
            if self.utc_ms is not None:
                una_vez, ms = divmod(self.utc_ms, 1000)
                utc = datetime.fromtimestamp(una_vez, timezone.utc)
                resumen += f" · {utc:%Y-%m-%d %H:%M:%S}.{ms:03d} UTC"
            elif self.grafica.reloj_dispositivo:
                resumen += " · RTC sin hora sincronizada"
        else:
            resumen = (
                "Pulsa Iniciar sesión para adquirir datos."
                if self.sd_disponible and not self.sesion
                else "Esperando el primer dato del STM32…"
            )
        self.resumen.setText(resumen)
        self.grafica.update()

    def cerrar_puerto(self, mensaje=None):
        self.receptor.stop()
        self.refresco.stop()
        self.espera_sd.stop()
        self.cerrar_copia()
        self.sd_disponible = False
        self.sesion = self.orden_pendiente = None
        self.estado_sd.setText("Conecta el STM32")
        puerto, self.puerto = self.puerto, None
        self.actualizar_control_sesion()
        if puerto is not None:
            try:
                puerto.close()
            except (serial.SerialException, OSError):
                pass
        self.pendiente = b""
        self.estado.setText("●  Desconectado")
        self.estado.setStyleSheet("")
        self.conexion.setText("Conectar")
        self.puertos.setEnabled(True)
        self.buscar.setEnabled(True)
        self.resumen.setText(
            mensaje or f"Conexión cerrada · {self.numero} lecturas recibidas"
        )

    def closeEvent(self, evento):
        self.cerrar_puerto()
        super().closeEvent(evento)


def main():
    app = QApplication(sys.argv)
    app.setApplicationName("Atlas X | Banco de pruebas")
    app.setFont(QFont("Segoe UI", 10))
    app.setStyleSheet(ESTILO)
    ventana = BancoPruebas()
    ventana.show()
    return app.exec()


if __name__ == "__main__":
    sys.exit(main())
