# Adquisición USB

Banco_Pruebas.ioc configura I2C1 para el LIS3DSH (PB8/PB9), I2C2 para el MPU6050 (PB10/PB11) y USB CDC (PA11/PA12). Al arrancar se detecta primero el MPU6050. Si no responde o falla su inicialización, se prueba el LIS3DSH. Cada sensor usa su escala nominal de ±2 g.

El firmware intenta leer cada 10 ms. USB CDC envía líneas RAW,x,y,z con los tres valores sin filtrar, expresados en g según la sensibilidad nominal de cada sensor. Al enumerar USB o recibir CMD:ESTADO se emite un encabezado como [BOOT] fw=BANCO_PRUEBAS sensor=LIS3DSH fs=100. El campo fs indica la tasa nominal. El identificador NINGUNO indica que ambos sensores fallaron al inicializarse.

La transmisión es no bloqueante. Una lectura I2C fallida o un endpoint USB ocupado puede omitir una línea. Esta versión no incorpora hora de adquisición ni numeración de muestras. La hora registrada por el capturador corresponde a la recepción en el PC.

Para comprobar el flujo desde un PC, usa un terminal USB serie o el capturador incluido, que requiere pyserial.

    python tools/capturar_serie.py --puerto COM5 --duracion 10 --comando CMD:ESTADO

Compila en STM32CubeIDE o ejecuta tools/build-headless.ps1 con la toolchain configurada. El proyecto genera Debug/Banco_Pruebas.elf para la configuración Debug.
