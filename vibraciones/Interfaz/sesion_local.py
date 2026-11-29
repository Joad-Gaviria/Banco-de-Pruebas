"""Respaldo automático de las filas recibidas en una sesión."""

from datetime import datetime, timezone
import os
from pathlib import Path
import re
from time import perf_counter


CARPETA = Path.home() / "AtlasX" / "Banco_Pruebas" / "Sesiones"
CABECERA = "x_g,y_g,z_g,secuencia,t_ms,utc\n"


class CopiaSesion:
    def __init__(self, archivo_sd, carpeta=CARPETA):
        if not re.fullmatch(r"AX[0-9]{6}\.CSV", archivo_sd):
            raise ValueError("Nombre de sesión inválido")
        carpeta.mkdir(parents=True, exist_ok=True)
        sello = datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S%fZ")
        self.ruta = carpeta / f"{sello}_{archivo_sd.removesuffix('.CSV')}.csv.part"
        self.archivo = self.ruta.open("x", encoding="ascii", newline="")
        self.ultimo = None
        self.filas = 0
        self.parcial = False
        self.pendiente = True
        self.ultimo_sync = 0.0
        try:
            self.archivo.write(CABECERA)
            self.sincronizar()
        except OSError:
            self.archivo.close()
            raise

    def escribir(self, linea, secuencia):
        if self.ultimo is None:
            self.parcial = secuencia != 1
        elif (secuencia - self.ultimo) % (2**32) != 1:
            self.parcial = True

        self.archivo.write(linea[4:].decode("ascii") + "\n")
        self.ultimo = secuencia
        self.filas += 1
        self.pendiente = True

    def sincronizar(self, *, forzar=False):
        ahora = perf_counter()
        if self.pendiente and (forzar or ahora - self.ultimo_sync >= 1.0):
            self.archivo.flush()
            os.fsync(self.archivo.fileno())
            self.ultimo_sync = ahora
            self.pendiente = False

    def cerrar(self, *, confirmada=False, filas_sd=None):
        try:
            self.sincronizar(forzar=True)
        finally:
            self.archivo.close()
        if confirmada:
            parcial = self.parcial or (filas_sd is not None and self.filas != filas_sd)
            destino = (self.ruta.with_suffix("").with_suffix(".parcial.csv")
                       if parcial else self.ruta.with_suffix(""))
            self.ruta.rename(destino)
            self.ruta = destino
        return self.ruta
