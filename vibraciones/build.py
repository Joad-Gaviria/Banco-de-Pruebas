#!/usr/bin/env python3
"""
Script para compilar Interfaz.py en un ejecutable de Windows
Uso: python build.py
"""

import PyInstaller.__main__
import os
import sys


def build_exe():
    """Compila la aplicación usando PyInstaller"""

    # Ruta del script principal
    script_path = os.path.join(os.path.dirname(__file__), "Interfaz", "Interfaz.py")

    # Ruta de la carpeta Logo (necesaria para el SVG)
    # Logo se copia a Interfaz/ para facilitar el empaquetamiento
    logo_path = os.path.join(os.path.dirname(__file__), "Interfaz", "Logo")

    print("=" * 60)
    print("Compilando MONUMENTA SPECTRA...")
    print("=" * 60)
    print()

    # Argumentos de PyInstaller
    args = [
        script_path,  # Script principal
        "--name=MONUMENTA_SPECTRA",  # Nombre del ejecutable
        "--onefile",  # Crear un único archivo ejecutable
        "--windowed",  # Sin ventana de consola
        "--hidden-import=PyQt6.QtSvgWidgets",  # Importaciones ocultas necesarias
        "--hidden-import=matplotlib.backends.backend_qtagg",
        "--collect-all=matplotlib",  # Incluir todos los archivos de matplotlib
        "--collect-all=PyQt6",  # Incluir todos los archivos de PyQt6
        "--distpath=./dist",  # Carpeta de salida para el ejecutable
        "--workpath=./build",  # Carpeta temporal de compilación
        "--specpath=.",  # Ubicación del archivo .spec
    ]

    # Agregar carpeta Logo si existe
    if os.path.exists(logo_path):
        args.insert(4, f"--add-data={logo_path}{os.pathsep}Logo")
        print(f"✓ Se incluirá la carpeta Logo")
    else:
        print(f"⚠ Advertencia: Carpeta Logo no encontrada en {logo_path}")
        print(
            f"  La aplicación seguirá compilando, pero sin los recursos gráficos del logo"
        )
        print()

    # Agregar icono si existe
    icon_path = os.path.join(os.path.dirname(__file__), "icon.ico")
    if os.path.exists(icon_path):
        args.insert(4, f"--icon={icon_path}")
        print(f"✓ Se incluirá el icono personalizado")
    else:
        print(f"ℹ Icono personalizado no encontrado (opcional)")

    print()

    try:
        PyInstaller.__main__.run(args)
        print("\n" + "=" * 60)
        print("✓ Compilación exitosa!")
        print("=" * 60)
        print("\nEl ejecutable se encuentra en: ./dist/MONUMENTA_SPECTRA.exe")
        print("\nPuedes usar este archivo en cualquier máquina Windows sin")
        print("necesidad de instalar Python.")

    except Exception as e:
        print(f"\n✗ Error durante la compilación: {e}")
        sys.exit(1)


if __name__ == "__main__":
    build_exe()
