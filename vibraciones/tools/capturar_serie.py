#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Captura la salida serie del sismografo a un .log con marca de tiempo.

El firmware imprime su banner ~8 s despues del reset, asi que abre el puerto
antes de resetear la placa y no perderas los primeros prints.

Ejemplos:
    python tools/capturar_serie.py --puerto COM5 --etiqueta reposo
    python tools/capturar_serie.py --puerto COM5 --etiqueta golpeteo --duracion 90
    python tools/capturar_serie.py --sin-raw --etiqueta reposo
    python tools/capturar_serie.py --puertos

Detener: Ctrl+C. Deja un .log y un .json con los metadatos en
Sesiones/Pruebas/capturas/ (o donde indique --salida).
"""

import argparse
import datetime as dt
import json
import os
import re
import subprocess
import sys
import time

import serial
from serial.tools import list_ports


RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DIR_CAPTURAS = os.path.join(RAIZ, "Sesiones", "Pruebas", "capturas")

FORMATO_TS = "%H:%M:%S.%f"


def marca_de_tiempo():
    """HH:MM:SS.mmm (milisegundos, no microsegundos)."""
    return dt.datetime.now().strftime(FORMATO_TS)[:-3]


def _utf8_stdout():
    """Evita UnicodeEncodeError cuando la consola no es UTF-8."""
    for flujo in (sys.stdout, sys.stderr):
        try:
            flujo.reconfigure(encoding="utf-8", errors="replace")
        except Exception:
            pass


def commit_actual():
    try:
        salida = subprocess.check_output(
            ["git", "rev-parse", "--short", "HEAD"],
            cwd=RAIZ,
            text=True,
            stderr=subprocess.DEVNULL,
        )
        sucio = subprocess.check_output(
            ["git", "status", "--porcelain"],
            cwd=RAIZ,
            text=True,
            stderr=subprocess.DEVNULL,
        ).strip()
        return salida.strip() + (" (+cambios sin commitear)" if sucio else "")
    except Exception:
        return "desconocido"


def listar_puertos():
    puertos = list(list_ports.comports())
    if not puertos:
        print("No se detecto ningun puerto serie.")
        return
    print("Puertos serie disponibles:")
    for p in puertos:
        print("  {:8s} {}".format(p.device, p.description or ""))


def limpiar_etiqueta(texto):
    limpio = re.sub(r"[^0-9A-Za-z_-]+", "-", texto).strip("-")
    return limpio or "sin_etiqueta"


def main():
    _utf8_stdout()

    ap = argparse.ArgumentParser(
        description="Captura la salida serie del sismografo a un log con timestamps."
    )
    ap.add_argument("--puerto", default="COM5", help="Puerto serie (por defecto COM5)")
    ap.add_argument("--baudios", type=int, default=115200, help="Baudios (USB CDC los ignora)")
    ap.add_argument("--etiqueta", default="sin_etiqueta",
                    help="Etiqueta de la prueba: reposo, golpeteo, cambio-1...")
    ap.add_argument("--salida", default=DIR_CAPTURAS,
                    help="Carpeta de destino (por defecto Sesiones/Pruebas/capturas)")
    ap.add_argument("--duracion", type=float, default=0.0,
                    help="Segundos de captura; 0 = hasta Ctrl+C")
    ap.add_argument("--sin-raw", action="store_true",
                    help="No guardar las lineas RAW (reduce mucho el tamano)")
    ap.add_argument("--comando", action="append", default=[],
                    help="Comando a enviar tras abrir el puerto (repetible). "
                         "Ej.: --comando CMD:CALIB")
    ap.add_argument("--ciclos", type=int, default=0,
                    help="Detenerse tras N bloques ESPECTRO_END (0 = sin limite)")
    ap.add_argument("--desde-calibrado", action="store_true",
                    help="Contar los --ciclos solo despues de la linea 'LB grabada'")
    ap.add_argument("--puertos", action="store_true",
                    help="Lista los puertos serie y sale")
    args = ap.parse_args()

    if args.puertos:
        listar_puertos()
        return 0

    os.makedirs(args.salida, exist_ok=True)
    sello = dt.datetime.now().strftime("%Y%m%d_%H%M%S")
    etiqueta = limpiar_etiqueta(args.etiqueta)
    base = os.path.join(args.salida, "raw_{}_{}".format(sello, etiqueta))
    ruta_log = base + ".log"
    ruta_json = base + ".json"

    try:
        puerto = serial.Serial(args.puerto, args.baudios, timeout=0.2)
    except serial.SerialException as exc:
        print("[ERROR] No se pudo abrir {}: {}".format(args.puerto, exc))
        print("        Cierra la interfaz PyQt si la tienes usando ese puerto.")
        listar_puertos()
        return 1

    inicio = dt.datetime.now()
    commit = commit_actual()
    sensor = None
    n_lineas = 0
    n_raw = 0
    n_bloques = 0
    ciclos_contados = 0
    calibrado_visto = False
    detener = False
    comandos_enviados = []
    ultimo_di = None
    ultimo_aviso = 0.0
    t0 = time.monotonic()
    cortado = False
    motivo_fin = "Ctrl+C"

    for comando in args.comando:
        texto = comando.strip()
        if not texto:
            continue
        try:
            puerto.write((texto + "\n").encode("utf-8"))
            puerto.flush()
            comandos_enviados.append(texto)
            print("[CAPTURA] comando enviado: {}".format(texto))
            time.sleep(0.05)
        except serial.SerialException as exc:
            print("[ERROR] No se pudo enviar '{}': {}".format(texto, exc))

    print("[CAPTURA] {} @ {} baudios".format(args.puerto, args.baudios))
    print("[CAPTURA] etiqueta: {} | commit: {}".format(etiqueta, commit))
    print("[CAPTURA] archivo: {}".format(ruta_log))
    print("[CAPTURA] esperando datos (banner ~8 s tras el reset)... Ctrl+C para terminar.")

    with open(ruta_log, "w", encoding="utf-8", newline="\n") as salida:
        salida.write("# captura serie sismografo\n")
        salida.write("# inicio: {}\n".format(inicio.isoformat(timespec="seconds")))
        salida.write("# puerto: {}  baudios: {}\n".format(args.puerto, args.baudios))
        salida.write("# etiqueta: {}\n".format(etiqueta))
        salida.write("# commit: {}\n".format(commit))
        salida.write("# formato: HH:MM:SS.mmm<TAB>linea\n")
        for comando in comandos_enviados:
            salida.write("# comando: {}\n".format(comando))
        if args.ciclos > 0:
            salida.write("# ciclos_objetivo: {}\n".format(args.ciclos))
        if args.sin_raw:
            salida.write("# nota: lineas RAW omitidas (--sin-raw)\n")

        buffer = bytearray()
        try:
            while True:
                if args.duracion > 0 and (time.monotonic() - t0) >= args.duracion:
                    motivo_fin = "duracion alcanzada"
                    break

                cruda = puerto.readline()
                if not cruda:
                    continue

                # readline puede devolver una linea partida si vence el timeout:
                # se acumula hasta tener el salto de linea.
                buffer.extend(cruda)
                if not buffer.endswith(b"\n"):
                    continue

                linea = buffer.decode("utf-8", errors="replace").rstrip("\r\n")
                buffer.clear()
                if not linea:
                    continue
                if args.sin_raw and linea.startswith("RAW,"):
                    continue

                marca = marca_de_tiempo()
                salida.write("{}\t{}\n".format(marca, linea))

                n_lineas += 1
                if linea.startswith("RAW,"):
                    n_raw += 1
                if "LB grabada" in linea:
                    calibrado_visto = True
                if linea.strip() == "ESPECTRO_END":
                    n_bloques += 1
                    if (not args.desde_calibrado) or calibrado_visto:
                        ciclos_contados += 1
                        if args.ciclos > 0 and ciclos_contados >= args.ciclos:
                            motivo_fin = "ciclos alcanzados"
                            detener = True
                if sensor is None and linea.startswith("Sensor ") and "OK" in linea:
                    sensor = linea.strip()
                if sensor is None and linea.startswith("[BOOT]"):
                    # El banner lleva sensor=<nombre>; se repite con CMD:CALIB,
                    # así una captura que empieza a mitad de sesión también lo
                    # deja anotado en el .json.
                    coincidencia_sensor = re.search(r"sensor=(\S+)", linea)
                    if coincidencia_sensor:
                        sensor = coincidencia_sensor.group(1)
                if linea.startswith("DI:"):
                    ultimo_di = linea.strip()

                if detener:
                    break

                ahora = time.monotonic()
                if (ahora - ultimo_aviso) >= 2.0:
                    ultimo_aviso = ahora
                    transcurrido = ahora - t0
                    sys.stdout.write(
                        "\r[CAPTURA] {:6.1f} s | {:07d} lineas | {:02d} espectros | {}".format(
                            transcurrido, n_lineas, n_bloques,
                            ultimo_di if ultimo_di else "(sin DI aun)"
                        )
                    )
                    sys.stdout.flush()

        except KeyboardInterrupt:
            motivo_fin = "Ctrl+C"
        except serial.SerialException as exc:
            cortado = True
            motivo_fin = "puerto cerrado: {}".format(exc)
        finally:
            if buffer:
                linea = buffer.decode("utf-8", errors="replace").rstrip("\r")
                if linea:
                    marca = marca_de_tiempo()
                    salida.write("{}\t{}\n".format(marca, linea))
                    n_lineas += 1
            fin = dt.datetime.now()
            salida.write("# fin: {}\n".format(fin.isoformat(timespec="seconds")))
            salida.write("# motivo_fin: {}\n".format(motivo_fin))
            salida.write("# lineas: {}\n".format(n_lineas))
            salida.write("# bloques_espectro: {}\n".format(n_bloques))
            if sensor:
                salida.write("# sensor: {}\n".format(sensor))
            try:
                puerto.close()
            except Exception:
                pass

    fin = dt.datetime.now()
    duracion = (fin - inicio).total_seconds()
    metadatos = {
        "archivo": os.path.basename(ruta_log),
        "puerto": args.puerto,
        "baudios": args.baudios,
        "etiqueta": etiqueta,
        "commit": commit,
        "sensor_detectado": sensor,
        "inicio": inicio.isoformat(timespec="seconds"),
        "fin": fin.isoformat(timespec="seconds"),
        "duracion_s": round(duracion, 1),
        "lineas": n_lineas,
        "lineas_raw": n_raw,
        "bloques_espectro": n_bloques,
        "ciclos_contados": ciclos_contados,
        "ciclos_objetivo": args.ciclos,
        "calibrado_visto": calibrado_visto,
        "comandos": comandos_enviados,
        "raw_incluido": not args.sin_raw,
        "motivo_fin": motivo_fin,
    }
    with open(ruta_json, "w", encoding="utf-8") as salida_json:
        json.dump(metadatos, salida_json, ensure_ascii=False, indent=2)

    print()
    print("[CAPTURA] fin ({})".format(motivo_fin))
    print("[CAPTURA] {:.1f} s | {} lineas | {} espectros".format(
        duracion, n_lineas, n_bloques))
    print("[CAPTURA] log:  {}".format(ruta_log))
    print("[CAPTURA] json: {}".format(ruta_json))
    if n_bloques == 0:
        print("[AVISO] No se cerro ningun bloque ESPECTRO_END: "
              "revisa que la placa este corriendo y que el puerto sea el correcto.")

    return 2 if cortado else 0


if __name__ == "__main__":
    sys.exit(main())
