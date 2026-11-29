# Banco_Pruebas

Firmware de adquisición triaxial sobre STM32H723VGT6. La rama de trabajo del banco es independiente de la rama copiada de Monumenta Spectra.

- La adquisición y selección del sensor viven en Core/Src/main.c. El MPU6050 usa I2C2 y el LIS3DSH usa I2C1.
- El formato activo y el método de captura están en [Adquisición USB](docs/adquisicion-usb.md). Interfaz/ y los documentos anteriores conservan el cliente y el protocolo de Monumenta Spectra como referencia.
- Banco_Pruebas.ioc es la configuración de CubeMX. Conserva el código propio de los archivos generados dentro de los bloques USER CODE. No edites a mano la biblioteca HAL de Drivers/ ni la pila USB de Middlewares/ST/.
- Compila con STM32CubeIDE 1.16.1 o con tools/build-headless.ps1. La carpeta Debug/ y las rutas de toolchain locales se generan fuera de Git.
