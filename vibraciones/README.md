# Atlas X · Banco de pruebas

Aplicación de escritorio para visualizar la aceleración de los tres ejes que el STM32H723 envía por USB CDC.

## Abrir la interfaz

Desde la raíz del proyecto, con Python 3.10 o superior:

    python -m pip install -r requirements.txt
    python Interfaz/Interfaz.py

Cierra la conexión del puerto en MobaXterm antes de pulsar Conectar. La aplicación muestra los últimos diez segundos y el valor más reciente de cada eje en g. La escala se adapta a cada señal. Activa Fijar escala ±2 g para comparar los tres ejes con la misma escala.

La gráfica usa el tiempo de adquisición del STM32 cuando está disponible. Al conectar una placa sin hora sincronizada, la aplicación ajusta el RTC con la hora UTC del PC. Con el firmware anterior, la gráfica usa el tiempo de recepción del PC.

**Iniciar sesión** abre la microSD y comienza la adquisición. **Finalizar sesión** guarda los últimos datos y confirma el CSV. El visor mantiene una copia automática en AtlasX/Banco_Pruebas/Sesiones dentro de tu carpeta de usuario.

[Protocolo USB](docs/adquisicion-usb.md) · [microSD y pinout de WeAct](docs/microsd.md)

## Empaquetar en Windows

Para generar un ejecutable, instala PyInstaller y ejecuta el empaquetador:

    python -m pip install "PyInstaller>=6.8,<7"
    python build.py

El ejecutable queda en dist/AtlasX_Banco_Pruebas.exe.
