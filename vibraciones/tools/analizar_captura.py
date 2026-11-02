#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Analiza un log de captura del sismografo y genera informe, CSV y graficas.

Uso:
    python tools/analizar_captura.py                      # ultimo log de capturas/
    python tools/analizar_captura.py ruta/al/log.log
    python tools/analizar_captura.py log.log --sin-graficas
    python tools/analizar_captura.py log.log --salida Sesiones/Pruebas/analisis/prueba1

Lee el .log que produce tools/capturar_serie.py (o cualquier log con el mismo
formato) y escribe en Sesiones/Pruebas/analisis/<nombre-del-log>/:
    resumen.md, ciclos.csv, picos.csv, espectros.csv y PNG de espectros,
    mapa tiempo-frecuencia, DI, picos y tiempos.
"""

import argparse
import collections
import csv
import datetime as dt
import glob
import json
import math
import os
import re
import statistics
import sys


RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DIR_CAPTURAS = os.path.join(RAIZ, "Sesiones", "Pruebas", "capturas")
DIR_ANALISIS = os.path.join(RAIZ, "Sesiones", "Pruebas", "analisis")

TS_RE = re.compile(r"^(\d{2}):(\d{2}):(\d{2})\.(\d{3,6})\t(.*)$")
W_CABECERA_RE = re.compile(r"\[W\]\s+n_muestras=(\d+)\s+n_min=(\d+)\s+paso=(\d+)")
W_VENTANA_RE = re.compile(r"\[W\]\s+ventana\s+(\d+):\s+FFT_ret=(-?\d+)\s+(\d+)\s+ms")
W_TOTAL_RE = re.compile(r"Welch termino:\s*(\d+)\s+ventanas en\s+(\d+)\s+ms")
W_RESUMEN_RE = re.compile(
    r"\[W\]\s+Welch:\s+n=(\d+)\s+n_min=(\d+)\s+paso=(\d+)\s*\|\s*"
    r"(\d+)\s+ventanas,\s*(\d+)\s+ms total,\s*([\d.]+)\s+ms/ventana\s+"
    r"\(max\s+(\d+)\)")
P_TOTAL_RE = re.compile(r"Picos:\s*(\d+)\s+encontrados en\s+(\d+)\s+ms")
P_RESUMEN_RE = re.compile(
    r"\[P\]\s+Deteccion:.*candidatos=(\d+).*picos=(\d+).*?(\d+)\s*ms\s*$")
PICO_RE = re.compile(r"^PICO\s+(\d+):\s*([-+0-9.eE]+)\s+Hz\s+mag=([-+0-9.eE]+)")
DI_RE = re.compile(
    r"^DI:\s*([-+0-9.eE]+)\s+Estado:\s*(\d)(?:\s+Ciclo:\s*(\d+))?")
PICOS_RE = re.compile(r"^PICOS:\s*(\d+)")
PAR_RE = re.compile(r"^\s*([-+0-9.eE]+)\s*,\s*([-+0-9.eE]+)\s*$")
ESPECTRO_META_RE = re.compile(r"^ESPECTRO_META,\s*(\d+),\s*(\d+),\s*([\d.]+)")
ESPECTRO_FIN_RE = re.compile(r"^ESPECTRO_FIN,\s*(\d+),\s*(\d+)")

ESTADOS = {0: "SANO", 1: "VIGILAR", 2: "ALERTA"}
COLORES_ESTADO = {0: "#2e7d32", 1: "#ef6c00", 2: "#c62828"}


def _utf8_stdout():
    for flujo in (sys.stdout, sys.stderr):
        try:
            flujo.reconfigure(encoding="utf-8", errors="replace")
        except Exception:
            pass


def fmt(valor, decimales=3):
    if valor is None:
        return "-"
    if isinstance(valor, float):
        return ("{:.%df}" % decimales).format(valor)
    return str(valor)


def leer_log(ruta):
    """Devuelve (metadatos, [(segundos_o_None, texto), ...])."""
    metadatos = {}
    lineas = []
    t0 = None

    with open(ruta, "r", encoding="utf-8", errors="replace") as archivo:
        for cruda in archivo:
            texto = cruda.rstrip("\r\n")
            if not texto:
                continue
            if texto.startswith("#"):
                cuerpo = texto.lstrip("#").strip()
                if ":" in cuerpo:
                    clave, valor = cuerpo.split(":", 1)
                    metadatos[clave.strip()] = valor.strip()
                continue

            coincidencia = TS_RE.match(texto)
            if coincidencia:
                h, m, s, fraccion, cuerpo = coincidencia.groups()
                t = (int(h) * 3600 + int(m) * 60 + int(s)
                     + int(fraccion) / (10.0 ** len(fraccion)))
                if t0 is None:
                    t0 = t
                lineas.append((t - t0, cuerpo))
            else:
                lineas.append((None, texto))

    return metadatos, lineas


def nuevo_ciclo(ciclos, t, pendiente, implicito=False):
    ciclo = {
        "id": len(ciclos),
        "t": t,
        "bins": [],
        "picos": [],
        "n_picos_declarado": None,
        "di": None,
        "estado": None,
        "estado_texto": None,
        "ciclo_di": None,
        "calib": [],
        "welch_ms": list(pendiente["welch_ms"]),
        "welch_medio": pendiente["welch_medio"],
        "welch_max": pendiente["welch_max"],
        "welch_total_ms": pendiente["welch_total_ms"],
        "welch_ventanas": pendiente["welch_ventanas"],
        "n_muestras": pendiente["n_muestras"],
        "n_min": pendiente["n_min"],
        "paso": pendiente["paso"],
        "t2_ms": pendiente["t2_ms"],
        "t_deteccion_ms": pendiente["t_deteccion_ms"],
        "n_candidatos": pendiente["n_candidatos"],
        "picos_declarados": pendiente["picos_declarados"],
        "fft_ret_mal": pendiente["fft_ret_mal"],
        "meta": pendiente["meta"],
        "bins_declarados": None,
        "id_fin": None,
        "lineas_raras": 0,
        "inicio_implicito": implicito,
    }
    ciclos.append(ciclo)
    return ciclo


def parsear_ciclos(lineas):
    """Agrupa el log en ciclos: espectro + picos + DI + tiempos."""
    ciclos = []
    actual = None
    dentro_espectro = False
    pendiente = nuevo_pendiente()
    eventos = []
    corruptas = 0

    for t, texto in lineas:
        limpio = texto.strip()

        m_meta = ESPECTRO_META_RE.match(limpio)
        if m_meta:
            pendiente["meta"] = (int(m_meta.group(1)),
                                 int(m_meta.group(2)),
                                 float(m_meta.group(3)))
            continue

        if limpio == "ESPECTRO_START":
            actual = nuevo_ciclo(ciclos, t, pendiente)
            pendiente = nuevo_pendiente()
            dentro_espectro = True
            continue

        if limpio == "ESPECTRO_END":
            dentro_espectro = False
            continue

        m_fin = ESPECTRO_FIN_RE.match(limpio)
        if m_fin:
            if actual is not None:
                actual["id_fin"] = int(m_fin.group(1))
                actual["bins_declarados"] = int(m_fin.group(2))
            continue

        if not dentro_espectro:
            # Si se perdio el ESPECTRO_START, los pares "f,m" lo delatan.
            posible_par = PAR_RE.match(limpio)
            if posible_par:
                try:
                    frecuencia = float(posible_par.group(1))
                    magnitud = float(posible_par.group(2))
                except ValueError:
                    posible_par = None
                if posible_par is not None:
                    actual = nuevo_ciclo(ciclos, t, pendiente, implicito=True)
                    pendiente = nuevo_pendiente()
                    dentro_espectro = True
                    actual["bins"].append((frecuencia, magnitud))
                    continue

        if dentro_espectro:
            coincidencia = PAR_RE.match(limpio)
            if coincidencia:
                try:
                    frecuencia = float(coincidencia.group(1))
                    magnitud = float(coincidencia.group(2))
                    if actual is not None:
                        actual["bins"].append((frecuencia, magnitud))
                except ValueError:
                    if actual is not None:
                        actual["lineas_raras"] += 1
                continue

            # Cualquier otra linea cierra el bloque: el espectro se corto.
            dentro_espectro = False
            if actual is not None:
                actual["lineas_raras"] += 1
            # no continue: la linea se procesa como evento normal

        if limpio.startswith("T1:"):
            continue

        if limpio.startswith("T2:"):
            pendiente["t2_ms"] = _entero(limpio)
            continue

        if limpio.startswith("[W]"):
            m = W_RESUMEN_RE.search(limpio)
            if m:
                pendiente["n_muestras"] = int(m.group(1))
                pendiente["n_min"] = int(m.group(2))
                pendiente["paso"] = int(m.group(3))
                pendiente["welch_ventanas"] = int(m.group(4))
                pendiente["welch_total_ms"] = int(m.group(5))
                pendiente["welch_medio"] = float(m.group(6))
                pendiente["welch_max"] = int(m.group(7))
                continue
            m = W_CABECERA_RE.search(limpio)
            if m:
                pendiente["n_muestras"] = int(m.group(1))
                pendiente["n_min"] = int(m.group(2))
                pendiente["paso"] = int(m.group(3))
                continue
            m = W_VENTANA_RE.search(limpio)
            if m:
                pendiente["welch_ms"].append(int(m.group(3)))
                if int(m.group(2)) != 0:
                    pendiente["fft_ret_mal"] += 1
                continue
            m = W_TOTAL_RE.search(limpio)
            if m:
                pendiente["welch_ventanas"] = int(m.group(1))
                pendiente["welch_total_ms"] = int(m.group(2))
                continue
            continue

        if limpio.startswith("PICOS:"):
            m = PICOS_RE.match(limpio)
            if m and actual is not None:
                actual["n_picos_declarado"] = int(m.group(1))
            continue

        if limpio.startswith("PICO "):
            m = PICO_RE.match(limpio)
            if m and actual is not None:
                actual["picos"].append(
                    (int(m.group(1)), float(m.group(2)), float(m.group(3)))
                )
            continue

        if limpio.startswith("DI:"):
            m = DI_RE.match(limpio)
            if m and actual is not None:
                actual["di"] = float(m.group(1))
                actual["estado"] = int(m.group(2))
                actual["ciclo_di"] = int(m.group(3)) if m.group(3) else None
            continue

        if limpio.startswith(">>>"):
            if actual is not None:
                actual["estado_texto"] = limpio.lstrip("> ").strip()
            continue

        if limpio.startswith("[CALIB]"):
            if actual is not None:
                actual["calib"].append(limpio)
            eventos.append(limpio)
            continue

        m = P_RESUMEN_RE.search(limpio)
        if m:
            # Se imprime durante SHM_Procesar, antes de ESPECTRO_START:
            # pertenece al ciclo que aun no se ha creado.
            pendiente["n_candidatos"] = int(m.group(1))
            pendiente["picos_declarados"] = int(m.group(2))
            pendiente["t_deteccion_ms"] = int(m.group(3))
            continue

        m = P_TOTAL_RE.search(limpio)
        if m:
            pendiente["picos_declarados"] = int(m.group(1))
            pendiente["t_deteccion_ms"] = int(m.group(2))
            continue

        if "\ufffd" in texto:
            corruptas += 1

        if any(clave in limpio for clave in
               ("ERROR", "WARNING", "HardFault", "[POST_EVENTO]", "Sensor ",
                "Sistema CALIBRADO", "[DISPLAY]", "[HP]",
                "[BOOT]", "[CMD]", "[ESTADO]")):
            eventos.append(limpio)

    return ciclos, eventos, corruptas


def nuevo_pendiente():
    return {
        "welch_ms": [],
        "welch_medio": None,
        "welch_max": None,
        "welch_total_ms": None,
        "welch_ventanas": None,
        "n_muestras": None,
        "n_min": None,
        "paso": None,
        "t2_ms": None,
        "t_deteccion_ms": None,
        "n_candidatos": None,
        "picos_declarados": None,
        "meta": None,
        "fft_ret_mal": 0,
    }


def _entero(texto):
    """Extrae un entero de una linea (p. ej. la latencia de T2)."""
    coincidencia = re.search(r"en\s+(\d+)", texto)
    if coincidencia:
        return int(coincidencia.group(1))
    numeros = re.findall(r"\d+", texto)
    return int(numeros[-1]) if numeros else None


def resumir_ciclo(ciclo):
    """Calcula metricas derivadas de un ciclo."""
    bins = ciclo["bins"]
    resumen = {
        "bins": len(bins),
        "f_pico": None,
        "mag_pico": None,
        "fuente_pico": "-",
        "paso_ok": None,
        "fft_ms_medio": None,
        "fft_ms_max": None,
    }

    if ciclo["welch_medio"] is not None:
        resumen["fft_ms_medio"] = ciclo["welch_medio"]
        resumen["fft_ms_max"] = ciclo["welch_max"]
    elif ciclo["welch_ms"]:
        resumen["fft_ms_medio"] = sum(ciclo["welch_ms"]) / len(ciclo["welch_ms"])
        resumen["fft_ms_max"] = max(ciclo["welch_ms"])

    if ciclo["picos"]:
        _, f, m = max(ciclo["picos"], key=lambda p: p[2])
        resumen["f_pico"] = f
        resumen["mag_pico"] = m
        resumen["fuente_pico"] = "firmware"
    elif len(bins) > 1:
        f, m = max((b for b in bins if b[0] > 0.5), key=lambda b: b[1])
        resumen["f_pico"] = f
        resumen["mag_pico"] = m
        resumen["fuente_pico"] = "espectro"

    if len(bins) > 2:
        frecuencias = [b[0] for b in bins]
        pasos = [b - a for a, b in zip(frecuencias, frecuencias[1:])]
        # Las frecuencias llegan con 3 decimales: tolerar el redondeo.
        resumen["paso_ok"] = (max(pasos) - min(pasos)) < 2e-3
        # Con lineas perdidas hay huecos de 2, 3... bins: el paso real es el minimo.
        resumen["paso_hz"] = min(pasos)

    return resumen


def tasa_raw(lineas):
    """Estima la frecuencia de las lineas RAW contando por segundo.

    No usa diferencias entre timestamps: Windows entrega el CDC por rafagas,
    asi que muchas lineas comparten milisegundo y las diferencias no nulas
    miden el tamano de la rafaga, no el periodo.
    """
    marcas = [t for t, texto in lineas if t is not None and texto.startswith("RAW,")]
    if len(marcas) < 20:
        return None

    por_segundo = collections.Counter(int(t) for t in marcas)
    if len(por_segundo) < 2:
        return None

    # Descartar el primer y el ultimo segundo: estan incompletos.
    extremos = {min(por_segundo), max(por_segundo)}
    valores = [n for segundo, n in por_segundo.items() if segundo not in extremos]
    if not valores:
        valores = list(por_segundo.values())
    return float(statistics.median(valores))


def raw_esperado(lineas):
    """Deduce la tasa RAW esperada de la linea [BOOT] (fs y raw=1/n)."""
    for _, texto in lineas:
        if not texto.startswith("[BOOT]"):
            continue
        fs = re.search(r"fs=([\d.]+)", texto)
        dec = re.search(r"raw=1/(\d+)", texto)
        if fs and dec:
            try:
                return float(fs.group(1)) / float(dec.group(1))
            except (ValueError, ZeroDivisionError):
                return None
    return None



def campo_de_boot(lineas, clave):
    """Valor de un campo `clave=valor` del banner [BOOT].

    CMD:CALIB reimprime el banner, asi que tambien funciona en capturas que
    empiezan a mitad de sesion.
    """
    patron = re.compile(r"\b" + re.escape(clave) + r"=(\S+)")
    for _, texto in lineas:
        if not texto.startswith("[BOOT]"):
            continue
        coincidencia = patron.search(texto)
        if coincidencia:
            return coincidencia.group(1)
    return None


def sensor_de_boot(lineas):
    """Nombre del sensor segun el banner [BOOT] (campo sensor=)."""
    return campo_de_boot(lineas, "sensor")



def huecos(lineas, umbral=3.0, maximo=5):
    """Devuelve los huecos temporales mayores que `umbral` segundos."""
    listado = []
    anterior = None
    for t, _ in lineas:
        if t is None:
            continue
        if anterior is not None and (t - anterior) > umbral:
            listado.append((anterior, t, t - anterior))
        anterior = t
    return listado[:maximo]


def escribir_csv(ruta, cabecera, filas):
    with open(ruta, "w", encoding="utf-8", newline="") as archivo:
        escritor = csv.writer(archivo)
        escritor.writerow(cabecera)
        escritor.writerows(filas)


def generar_graficas(ciclos, resumenes, carpeta, frec_max=20.0):
    """Genera las PNG. Devuelve (lista_de_archivos, aviso_o_None)."""
    try:
        import matplotlib
        matplotlib.use("Agg")
        import matplotlib.pyplot as plt
        import numpy as np
    except Exception as exc:  # pragma: no cover - depende del entorno
        return [], "No se pudieron generar graficas: {}".format(exc)

    plt.rcParams["axes.unicode_minus"] = False
    plt.rcParams["figure.autolayout"] = True
    generados = []

    utiles = [c for c in ciclos if c["bins"]]
    if not utiles:
        return [], "No hay espectros con datos: no se generan graficas."

    # 01 - espectros superpuestos
    fig, ejes = plt.subplots(figsize=(10, 6))
    mapa = plt.get_cmap("viridis")
    total = max(len(utiles) - 1, 1)
    for indice, ciclo in enumerate(utiles):
        f = [b[0] for b in ciclo["bins"]]
        m = [b[1] for b in ciclo["bins"]]
        ejes.plot(f, m, linewidth=0.9, color=mapa(indice / total),
                  label="ciclo {}".format(ciclo["id"]))
    ejes.set_xlim(0, frec_max)
    ejes.set_ylim(bottom=0)
    ejes.set_xlabel("Frecuencia (Hz)")
    ejes.set_ylabel("Magnitud (g, normalizada 1/(N/2))")
    ejes.set_title("Espectros Welch capturados")
    ejes.grid(alpha=0.3)
    if len(utiles) <= 8:
        ejes.legend(fontsize=8)
    else:
        escalar = plt.cm.ScalarMappable(cmap=mapa)
        escalar.set_array(np.arange(len(utiles)))
        fig.colorbar(escalar, ax=ejes, label="ciclo")
    ruta = os.path.join(carpeta, "01_espectros.png")
    fig.savefig(ruta, dpi=130)
    plt.close(fig)
    generados.append(ruta)

    # 02 - mapa tiempo-frecuencia
    paso = min([r.get("paso_hz") or 0.195 for r in resumenes if r["bins"]])
    if paso and paso > 0:
        malla = np.arange(paso, frec_max, paso)
        matriz = []
        for ciclo in utiles:
            f = [b[0] for b in ciclo["bins"]]
            m = [b[1] for b in ciclo["bins"]]
            orden = sorted(range(len(f)), key=lambda i: f[i])
            f = [f[i] for i in orden]
            m = [m[i] for i in orden]
            matriz.append(np.interp(malla, f, m))
        fig, ejes = plt.subplots(figsize=(10, 5))
        imagen = ejes.imshow(
            np.array(matriz), aspect="auto", origin="upper",
            extent=[malla[0], malla[-1], len(utiles) - 0.5, -0.5],
            cmap="magma",
        )
        ejes.set_xlabel("Frecuencia (Hz)")
        ejes.set_ylabel("Ciclo")
        ejes.set_title("Mapa tiempo-frecuencia (magnitud)")
        fig.colorbar(imagen, ax=ejes, label="g")
        ruta = os.path.join(carpeta, "02_mapa_tiempo_frecuencia.png")
        fig.savefig(ruta, dpi=130)
        plt.close(fig)
        generados.append(ruta)

    # 03 - Damage Index
    con_di = [c for c in ciclos if c["di"] is not None]
    if con_di:
        fig, ejes = plt.subplots(figsize=(9, 4.5))
        x = [c["id"] for c in con_di]
        y = [c["di"] for c in con_di]
        colores = [COLORES_ESTADO.get(c["estado"] or 0, "#555555") for c in con_di]
        ejes.scatter(x, y, c=colores, s=45, zorder=3)
        ejes.plot(x, y, color="#999999", linewidth=0.8, zorder=2)
        ejes.axhline(0.02, color=COLORES_ESTADO[1], linestyle="--",
                     linewidth=1, label="VIGILAR (2 %)")
        ejes.axhline(0.05, color=COLORES_ESTADO[2], linestyle="--",
                     linewidth=1, label="ALERTA (5 %)")
        ejes.set_xlabel("Ciclo")
        ejes.set_ylabel("Damage Index (solo frecuencia)")
        ejes.set_title("Evolucion del Damage Index")
        ejes.grid(alpha=0.3)
        ejes.legend(fontsize=8)
        ruta = os.path.join(carpeta, "03_damage_index.png")
        fig.savefig(ruta, dpi=130)
        plt.close(fig)
        generados.append(ruta)

    # 04 - picos del firmware por ciclo
    con_picos = [c for c in ciclos if c["picos"]]
    if con_picos:
        fig, ejes = plt.subplots(figsize=(9, 4.5))
        for ciclo in con_picos:
            for orden, f, m in ciclo["picos"]:
                ejes.scatter(ciclo["id"], f, s=max(15, min(180, m * 40000)),
                             color="#1565c0", alpha=0.75)
        ejes.set_xlabel("Ciclo")
        ejes.set_ylabel("Frecuencia del pico (Hz)")
        ejes.set_title("Picos detectados por el firmware (tamano ~ magnitud)")
        ejes.grid(alpha=0.3)
        ruta = os.path.join(carpeta, "04_picos.png")
        fig.savefig(ruta, dpi=130)
        plt.close(fig)
        generados.append(ruta)

    # 05 - tiempos por ciclo
    con_tiempos = [c for c in ciclos if c["welch_ms"] or c["t2_ms"]]
    if con_tiempos:
        fig, ejes = plt.subplots(figsize=(9, 4.5))
        ids = [c["id"] for c in con_tiempos]
        fft_medio = [statistics.mean(c["welch_ms"]) if c["welch_ms"] else float("nan")
                     for c in con_tiempos]
        t2 = [c["t2_ms"] if c["t2_ms"] is not None else float("nan")
              for c in con_tiempos]
        ejes.plot(ids, fft_medio, marker="o", label="FFT media por ventana (ms)")
        ejes.plot(ids, t2, marker="s", label="T2 SHM_Procesar (ms)")
        ejes.set_xlabel("Ciclo")
        ejes.set_ylabel("Tiempo (ms)")
        ejes.set_title("Tiempos de procesamiento")
        ejes.grid(alpha=0.3)
        ejes.legend(fontsize=8)
        ruta = os.path.join(carpeta, "05_tiempos.png")
        fig.savefig(ruta, dpi=130)
        plt.close(fig)
        generados.append(ruta)

    return generados, None


def escribir_resumen(ruta, ruta_log, metadatos, ciclos, resumenes, eventos,
                     corruptas, raw_hz, huecos_lista, graficas, aviso_graficas,
                     salida, frec_max=20.0, raw_ref=None):
    lineas = []
    lineas.append("# Analisis de captura\n")
    lineas.append("- **Log:** `{}`".format(os.path.basename(ruta_log)))
    lineas.append("- **Etiqueta:** {}".format(metadatos.get("etiqueta", "desconocida")))
    lineas.append("- **Commit:** {}".format(metadatos.get("commit", "desconocido")))
    lineas.append("- **Puerto:** {}".format(metadatos.get("puerto", "?")))
    lineas.append("- **Inicio:** {}".format(metadatos.get("inicio", "?")))
    lineas.append("- **Fin:** {}".format(metadatos.get("fin", "?")))
    if metadatos.get("sensor"):
        lineas.append("- **Sensor:** {}".format(metadatos["sensor"]))
    if metadatos.get("umbral"):
        lineas.append("- **Umbral de picos:** {} g".format(metadatos["umbral"]))
    if metadatos.get("pantalla") is not None:
        lineas.append("- **Pantalla durante la captura:** {}".format(
            "desactivada" if str(metadatos["pantalla"]) == "0" else "activada"))
    lineas.append("")

    lineas.append("## Integridad del enlace\n")
    lineas.append("- Ciclos (bloques de espectro): **{}**".format(len(ciclos)))
    conteos = [r["bins"] for r in resumenes]
    implicitos = [c["id"] for c in ciclos if c.get("inicio_implicito")]
    declarados_mal = [c["id"] for c in ciclos
                      if c.get("bins_declarados") is not None
                      and c["bins_declarados"] != len(c["bins"])]
    esperado = None
    pasos = [r.get("paso_hz") for r in resumenes if r.get("paso_hz")]
    if pasos and frec_max:
        paso_base = min(pasos)
        if paso_base > 0:
            esperado = int(math.floor(frec_max / paso_base + 1e-9))
    if conteos:
        lineas.append("- Bins por espectro: min **{}**, mediana **{}**, max **{}**".format(
            min(conteos), statistics.median(conteos), max(conteos)))
        if esperado:
            mediana = statistics.median(conteos)
            aviso = "OK" if mediana == esperado else "REVISAR"
            lineas.append("- Bins esperados (0-{:g} Hz): **{}** ({})".format(
                frec_max, esperado, aviso))
        cortos = [c["id"] for c, r in zip(ciclos, resumenes)
                  if abs(r["bins"] - statistics.median(conteos)) > 1]
        if cortos:
            lineas.append("- **Espectros incompletos** (difieren de la mediana): {}".format(
                ", ".join(str(i) for i in cortos)))
        irregulares = [c["id"] for c, r in zip(ciclos, resumenes) if r["paso_ok"] is False]
        if irregulares:
            lineas.append("- **Paso de frecuencia irregular** en ciclos: {}".format(
                ", ".join(str(i) for i in irregulares)))
        if implicitos:
            lineas.append("- **Bloques sin `ESPECTRO_START`** (linea perdida, "
                          "reconstruidos por sus pares): {}".format(
                              ", ".join(str(i) for i in implicitos)))
        if declarados_mal:
            lineas.append("- **Bloques incompletos segun `ESPECTRO_FIN`**: {}".format(
                ", ".join(str(i) for i in declarados_mal)))
    if raw_hz:
        if raw_ref:
            tolerancia = max(2.0, 0.3 * raw_ref)
            estado = "OK" if abs(raw_hz - raw_ref) <= tolerancia else "REVISAR"
            lineas.append("- Tasa estimada de lineas `RAW`: **{:.1f} Hz** "
                          "(referencia {:.0f} Hz, {})".format(
                              raw_hz, raw_ref, estado))
        else:
            # Sin [BOOT] no se conoce la decimacion: no inventar la referencia.
            lineas.append("- Tasa estimada de lineas `RAW`: **{:.1f} Hz** "
                          "(sin referencia: el log no incluye `[BOOT]`; "
                          "usa `CMD:CALIB` al inicio para que se reimprima)".format(
                              raw_hz))
    if corruptas:
        lineas.append("- Lineas con caracteres corruptos: **{}**".format(corruptas))
    if huecos_lista:
        lineas.append("- Huecos de mas de 3 s entre lineas: {}".format(
            ", ".join("{} s".format(fmt(h[2], 1)) for h in huecos_lista)))
    lineas.append("")

    lineas.append("## Ciclos\n")
    lineas.append("| Ciclo | Bins | Pico (Hz) | Magnitud | Fuente | Picos FW | DI | Estado | T2 (ms) | FFT ventana (ms) |")
    lineas.append("| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |")
    for ciclo, resumen in zip(ciclos, resumenes):
        estado = ESTADOS.get(ciclo["estado"], "-") if ciclo["estado"] is not None else "-"
        lineas.append("| {} | {} | {} | {} | {} | {} | {} | {} | {} | {} |".format(
            ciclo["id"],
            resumen["bins"],
            fmt(resumen["f_pico"], 2),
            fmt(resumen["mag_pico"], 6),
            resumen["fuente_pico"],
            ciclo["n_picos_declarado"] if ciclo["n_picos_declarado"] is not None else "-",
            fmt(ciclo["di"], 4),
            estado,
            fmt(ciclo["t2_ms"]),
            fmt(resumen["fft_ms_medio"], 1),
        ))
    lineas.append("")

    if eventos:
        lineas.append("## Eventos\n")
        for evento in eventos[:40]:
            lineas.append("- `{}`".format(evento))
        if len(eventos) > 40:
            lineas.append("- ... ({} eventos mas)".format(len(eventos) - 40))
        lineas.append("")

    alertas = []
    if not ciclos:
        alertas.append("No se encontro ningun bloque `ESPECTRO_START/END`: "
                       "revisa que la captura tenga datos y el puerto correcto.")
    incompletos = [c["id"] for c, r in zip(ciclos, resumenes)
                   if conteos and abs(r["bins"] - statistics.median(conteos)) > 1]
    if incompletos:
        alertas.append("Hay espectros incompletos: posible perdida de lineas del CDC.")
    if implicitos:
        alertas.append(
            "Se perdieron lineas `ESPECTRO_START` en los ciclos {}: hay perdida "
            "de datos en el enlace.".format(", ".join(str(i) for i in implicitos)))
    if declarados_mal:
        alertas.append(
            "El firmware declaro mas bins de los recibidos en los ciclos {}: "
            "perdida de lineas del espectro.".format(
                ", ".join(str(i) for i in declarados_mal)))
    if esperado and conteos and statistics.median(conteos) != esperado:
        alertas.append(
            "La mediana de bins ({}) no coincide con lo esperado para 0-{:g} Hz "
            "({}): revision de --frec-max o perdida sistematica de lineas.".format(
                statistics.median(conteos), frec_max, esperado))
    if any(c["fft_ret_mal"] for c in ciclos):
        alertas.append("Alguna ventana devolvio `FFT_ret != 0`.")
    if any(c["lineas_raras"] for c in ciclos):
        alertas.append("Hay lineas no parseables dentro de algun bloque de espectro.")
    alertas_di = [c["id"] for c in ciclos if c["estado"] == 2]
    if alertas_di:
        alertas.append("Ciclos en ALERTA (DI >= 5 %): {}".format(
            ", ".join(str(i) for i in alertas_di)))
    if raw_hz and raw_ref:
        tolerancia = max(2.0, 0.3 * raw_ref)
        if abs(raw_hz - raw_ref) > tolerancia:
            alertas.append(
                "Tasa de lineas `RAW` ({:.1f} Hz) fuera de la declarada "
                "({:.0f} Hz): revisa el sensor o el enlace.".format(raw_hz, raw_ref))
    if alertas:
        lineas.append("## Alertas\n")
        for alerta in alertas:
            lineas.append("- {}".format(alerta))
        lineas.append("")
    else:
        lineas.append("## Alertas\n\nSin alertas automaticas.\n")

    lineas.append("## Archivos generados\n")
    if graficas:
        for ruta_grafica in graficas:
            lineas.append("- `{}`".format(os.path.relpath(ruta_grafica, salida)))
    else:
        lineas.append("- Sin graficas. {}".format(aviso_graficas or ""))
    lineas.append("- `ciclos.csv`, `picos.csv`, `espectros.csv`")
    lineas.append("")

    with open(ruta, "w", encoding="utf-8") as archivo:
        archivo.write("\n".join(lineas))


def main():
    _utf8_stdout()

    ap = argparse.ArgumentParser(
        description="Analiza un log de captura del sismografo."
    )
    ap.add_argument("log", nargs="?",
                    help="Ruta del .log (por defecto, el mas reciente en capturas/)")
    ap.add_argument("--salida", default=None,
                    help="Carpeta de resultados (por defecto Sesiones/Pruebas/analisis/<log>)")
    ap.add_argument("--sin-graficas", action="store_true",
                    help="No generar PNG")
    ap.add_argument("--frec-max", type=float, default=20.0,
                    help="Frecuencia maxima representada (SHM_FREC_MAX_HZ, por defecto 20 Hz)")
    args = ap.parse_args()

    ruta_log = args.log
    if not ruta_log:
        candidatos = sorted(glob.glob(os.path.join(DIR_CAPTURAS, "*.log")))
        if not candidatos:
            print("[ERROR] No hay .log en {}: pasa la ruta como argumento.".format(
                DIR_CAPTURAS))
            return 1
        ruta_log = candidatos[-1]

    if not os.path.isfile(ruta_log):
        print("[ERROR] No existe el archivo: {}".format(ruta_log))
        return 1

    nombre = os.path.splitext(os.path.basename(ruta_log))[0]
    salida = args.salida or os.path.join(DIR_ANALISIS, nombre)
    os.makedirs(salida, exist_ok=True)

    metadatos, lineas = leer_log(ruta_log)
    ciclos, eventos, corruptas = parsear_ciclos(lineas)
    resumenes = [resumir_ciclo(c) for c in ciclos]
    raw_hz = tasa_raw(lineas)
    raw_ref = raw_esperado(lineas)
    huecos_lista = huecos(lineas)

    # JSON de metadatos de la captura, si existe junto al log
    ruta_json = os.path.splitext(ruta_log)[0] + ".json"
    if os.path.isfile(ruta_json):
        try:
            with open(ruta_json, "r", encoding="utf-8") as archivo:
                for clave, valor in json.load(archivo).items():
                    metadatos.setdefault(clave, valor)
        except Exception:
            pass

    # Sensor y condiciones de medida: el .json de capturar_serie.py las anota;
    # si falta (capturas viejas), se toman del banner [BOOT].
    if not metadatos.get("sensor"):
        metadatos["sensor"] = (metadatos.get("sensor_detectado")
                               or sensor_de_boot(lineas))
    for clave in ("umbral", "pantalla", "raw"):
        if not metadatos.get(clave):
            valor = campo_de_boot(lineas, clave)
            if valor:
                metadatos[clave] = valor

    escribir_csv(
        os.path.join(salida, "ciclos.csv"),
        ["ciclo", "bins", "bins_declarados", "f_pico_hz", "mag_pico_g",
         "fuente_pico", "picos_firmware", "di", "estado", "ciclo_di",
         "t2_ms", "welch_total_ms", "fft_ventana_ms_medio",
         "fft_ventana_ms_max", "t_deteccion_ms", "n_muestras", "n_min", "paso"],
        [[c["id"], r["bins"], c["bins_declarados"], r["f_pico"], r["mag_pico"],
          r["fuente_pico"], c["n_picos_declarado"], c["di"], c["estado"],
          c["ciclo_di"], c["t2_ms"], c["welch_total_ms"], r["fft_ms_medio"],
          r["fft_ms_max"], c["t_deteccion_ms"], c["n_muestras"], c["n_min"],
          c["paso"]]
         for c, r in zip(ciclos, resumenes)],
    )

    escribir_csv(
        os.path.join(salida, "picos.csv"),
        ["ciclo", "orden", "frecuencia_hz", "magnitud_g"],
        [[c["id"], orden, f, m] for c in ciclos for orden, f, m in c["picos"]],
    )

    escribir_csv(
        os.path.join(salida, "espectros.csv"),
        ["ciclo", "frecuencia_hz", "magnitud_g"],
        [[c["id"], f, m] for c in ciclos for f, m in c["bins"]],
    )

    graficas = []
    aviso_graficas = None
    if not args.sin_graficas:
        graficas, aviso_graficas = generar_graficas(
            ciclos, resumenes, salida, frec_max=args.frec_max)

    ruta_resumen = os.path.join(salida, "resumen.md")
    escribir_resumen(ruta_resumen, ruta_log, metadatos, ciclos, resumenes,
                     eventos, corruptas, raw_hz, huecos_lista, graficas,
                     aviso_graficas, salida, frec_max=args.frec_max,
                     raw_ref=raw_ref)

    print("[ANALISIS] log: {}".format(ruta_log))
    print("[ANALISIS] ciclos: {}".format(len(ciclos)))
    if resumenes and any(r["bins"] for r in resumenes):
        conteos = [r["bins"] for r in resumenes if r["bins"]]
        print("[ANALISIS] bins por espectro: min {} / mediana {} / max {}".format(
            min(conteos), statistics.median(conteos), max(conteos)))
    if raw_hz:
        referencia = " (ref. {:.0f} Hz)".format(raw_ref) if raw_ref else ""
        print("[ANALISIS] RAW estimado: {:.1f} Hz{}".format(raw_hz, referencia))
    print("[ANALISIS] resumen: {}".format(ruta_resumen))
    if graficas:
        print("[ANALISIS] graficas: {} PNG".format(len(graficas)))
    elif aviso_graficas:
        print("[ANALISIS] {}".format(aviso_graficas))
    print("[ANALISIS] tablas: ciclos.csv, picos.csv, espectros.csv")

    return 0


if __name__ == "__main__":
    sys.exit(main())
