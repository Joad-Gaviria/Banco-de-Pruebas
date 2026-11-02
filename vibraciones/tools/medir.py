#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Mide sin tocar el botón: reinicia la calibración y captura N ciclos limpios.

Envuelve a tools/capturar_serie.py enviando `CMD:CALIB` al firmware, esperando
a que termine la calibración ("LB grabada") y contando solo los ciclos
posteriores. Con `--comando` se puede mandar otro comando (p. ej. CMD:RESET).

`--pantalla off` y `--umbral <g>` se envían ANTES de `CMD:CALIB`, para que la
captura se haga con la pantalla desactivada (fs real ≈100 Hz) y con un umbral
de picos adecuado al reposo.

Uso:
    python tools/medir.py --etiqueta reposo
    python tools/medir.py --etiqueta reposo --pantalla off --umbral 0.0002
    python tools/medir.py --etiqueta golpeteo --ciclos 8
    python tools/medir.py --puerto COM5 --etiqueta reposo --salida Sesiones/Pruebas/capturas
"""

import argparse
import os
import subprocess
import sys

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CAPTURAR = os.path.join(RAIZ, "tools", "capturar_serie.py")


def main():
    ap = argparse.ArgumentParser(
        description="Captura limpia: CMD:CALIB + N ciclos tras calibrar.")
    ap.add_argument("--puerto", default="COM5", help="Puerto serie (COM5 por defecto)")
    ap.add_argument("--etiqueta", default="medicion",
                    help="Etiqueta de la prueba (reposo, golpeteo, ...)")
    ap.add_argument("--ciclos", type=int, default=6,
                    help="Ciclos a capturar despues de calibrar (por defecto 6)")
    ap.add_argument("--salida", default=None,
                    help="Carpeta de destino (por defecto Sesiones/Pruebas/capturas)")
    ap.add_argument("--duracion", type=float, default=300.0,
                    help="Tope de seguridad en segundos (por defecto 300)")
    ap.add_argument("--comando", default="CMD:CALIB",
                    help="Comando inicial (por defecto CMD:CALIB)")
    ap.add_argument("--umbral", default=None,
                    help="Umbral de picos en g, enviado antes de --comando "
                         "(p. ej. 0.0002). Sin este flag no se toca el umbral.")
    ap.add_argument("--pantalla", choices=["on", "off"], default=None,
                    help="Enviar CMD:PANTALLA 0/1 antes de --comando "
                         "(off = fs real a 100 Hz durante la captura)")
    ap.add_argument("--sin-raw", action="store_true",
                    help="No guardar las lineas RAW en el log")
    args = ap.parse_args()

    # Los comandos se envían al abrir el puerto, en este orden.
    comandos = []
    if args.umbral is not None:
        comandos.append("CMD:UMBRAL {}".format(args.umbral))
    if args.pantalla:
        comandos.append("CMD:PANTALLA {}".format(0 if args.pantalla == "off" else 1))
    comandos.append(args.comando)

    orden = [
        sys.executable, CAPTURAR,
        "--puerto", args.puerto,
        "--etiqueta", args.etiqueta,
        "--ciclos", str(args.ciclos),
        "--duracion", str(args.duracion),
    ]
    for comando in comandos:
        orden.extend(["--comando", comando])
    if args.comando.strip().upper() == "CMD:CALIB":
        orden.append("--desde-calibrado")
    if args.salida:
        orden.extend(["--salida", args.salida])
    if args.sin_raw:
        orden.append("--sin-raw")

    print("[MEDIR] {}".format(" ".join(orden)))
    return subprocess.call(orden)


if __name__ == "__main__":
    sys.exit(main())
