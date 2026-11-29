<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="vibraciones/Interfaz/Logo/banner-atlas-x-dark.png">
    <source media="(prefers-color-scheme: light)" srcset="vibraciones/Interfaz/Logo/banner-atlas-x.png">
    <img src="vibraciones/Interfaz/Logo/banner-atlas-x.png" alt="Atlas X · Banco de Pruebas" width="900" />
  </picture>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/Firmware-STM32H723-blue" alt="Firmware" />
  <img src="https://img.shields.io/badge/Interfaz-Python%203%20%7C%20PyQt6-brightgreen" alt="Interfaz" />
  <img src="https://img.shields.io/badge/Sensores-MPU6050%20%2F%20LIS3DSH-orange" alt="Sensores" />
  <img src="https://img.shields.io/badge/Enlace-USB%20CDC-lightgrey" alt="Enlace" />
</p>

# Atlas X · Banco de Pruebas

Banco de pruebas del proyecto **Atlas X**: adquirimos aceleración triaxial con un
STM32, la enviamos por USB a un PC y la visualizamos en tiempo real con Python.

Este repositorio es un **paraguas** pensado para alojar distintas pruebas. Cada
prueba vive en su propia carpeta y es independiente de las demás.

## Pruebas

| Carpeta | Qué hace |
| :--- | :--- |
| [`vibraciones/`](vibraciones) | Adquisición triaxial (X/Y/Z) a 100 Hz, con visualización en vivo y respaldo en microSD. |

## Estructura

```
Banco-de-Pruebas/
└── vibraciones/
    ├── Core/          Firmware STM32 (main.c, drivers I2C, SD y RTC)
    ├── Drivers/       HAL y CMSIS generados por CubeMX
    ├── Middlewares/   ST y FatFs (microSD)
    ├── USB_DEVICE/    Pila USB CDC
    ├── Interfaz/      Aplicación de escritorio (PyQt6)
    ├── docs/          Protocolo USB y microSD
    └── tools/         Build headless del firmware
```

## Inicio rápido

### Interfaz de escritorio

```bash
python -m pip install -r vibraciones/requirements.txt
python vibraciones/Interfaz/Interfaz.py
```

Conecta la placa, selecciona el puerto y pulsa **Conectar**. La gráfica muestra
los últimos diez segundos de cada eje en *g*.

### Firmware

Compila con **STM32CubeIDE** abriendo `vibraciones/Banco_Pruebas.ioc`, o por
línea de comandos:

```powershell
powershell -File vibraciones/tools/build-headless.ps1
```

## Documentación

- [Manual de la prueba de vibraciones](vibraciones/README.md)
- [Protocolo USB y marcas de tiempo](vibraciones/docs/adquisicion-usb.md)
- [Sesiones en microSD y pinout de la WeAct](vibraciones/docs/microsd.md)

## Créditos

Recursos gráficos de Atlas X: LASC 2027 · Marketing · Logo Nuevo.
