"""Empaqueta la interfaz de Atlas X en un ejecutable de Windows."""

from pathlib import Path

import PyInstaller.__main__


def main():
    raiz = Path(__file__).resolve().parent
    interfaz = raiz / "Interfaz"
    PyInstaller.__main__.run([
        str(interfaz / "Interfaz.py"),
        "--name", "AtlasX_Banco_Pruebas",
        "--onefile",
        "--windowed",
        "--add-data", f"{interfaz / 'Logo'}:Logo",
        "--distpath", str(raiz / "dist"),
        "--workpath", str(raiz / "build"),
        "--specpath", str(raiz / "build"),
    ])


if __name__ == "__main__":
    main()
