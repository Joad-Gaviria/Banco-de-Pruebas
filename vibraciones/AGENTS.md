# Banco_Pruebas

Proyecto de Atlas X para adquirir aceleración triaxial por STM32 y visualizarla en Python.

- El firmware y la selección de sensor están en Core/Src/main.c. El LIS3DSH usa I2C1 y el MPU6050 usa I2C2.
- La interfaz de escritorio vive en Interfaz/Interfaz.py. Los recursos gráficos están en Interfaz/Logo y proceden de LASC 2027 / Marketing / Logo Nuevo.
- Consulta [Adquisición USB](docs/adquisicion-usb.md) antes de modificar el contrato entre firmware e interfaz. Actualiza el consumidor y esa documentación junto con cualquier cambio al protocolo.
- Banco_Pruebas.ioc es la configuración de CubeMX. En los archivos generados deja el código propio dentro de los bloques USER CODE. Drivers/ y Middlewares/ST/ son dependencias generadas.
- Compila el firmware con STM32CubeIDE o con tools/build-headless.ps1. La interfaz se ejecuta con Python y las dependencias de requirements.txt.
