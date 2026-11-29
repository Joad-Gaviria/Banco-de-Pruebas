# Adquisición USB y marcas de tiempo

Banco_Pruebas.ioc configura I2C1 para el LIS3DSH (PB8/PB9), I2C2 para el MPU6050
(PB10/PB11) y USB CDC (PA11/PA12). Al arrancar se intenta iniciar el MPU6050
primero. Si falla, se prueba el LIS3DSH. Los dos usan su escala nominal de ±2 g.

## Formato de una lectura

    RAW,x,y,z,secuencia,t_ms,utc
    RAW,0.00984,-0.00804,0.94446,42,430,1795968000.123

- x, y, z son aceleraciones sin filtrar, en g.
- secuencia es el contador de intervalos de muestreo de la sesión. El primer
  intervalo vale 1. Si se pierde una transmisión, falla I2C o se omite un
  intervalo por retraso, el siguiente número recibido permite detectar el salto.
- t_ms es el contador en milisegundos del STM32 justo antes de leer por I2C. La
  adquisición intenta leer cada 10 ms. La marca corresponde al sondeo, con
  resolución nominal de 1 ms. Los contadores de 32 bits se desbordan en forma
  modular. La interfaz interpreta ese desbordamiento.
- utc es la hora aproximada del RTC como segundos Unix con fracción de tres
  dígitos. Si la placa todavía no tiene una hora válida, ese campo se envía vacío
  y la línea termina en coma. El intervalo entre muestras se calcula con t_ms.

## Sincronizar el RTC

Al enumerar USB o recibir CMD:ESTADO se emite un encabezado de estado.

    [BOOT] fw=BANCO_PRUEBAS sensor=LIS3DSH fs=100 ts=1 rtc=sin_hora

Python solicita el estado al conectarse. Envía la hora UTC del PC cuando el
firmware anuncia ts=1 y rtc=sin_hora. Si el RTC ya está ajustado, conserva su hora. En una terminal también se puede mandar
CMD:RTC,segundos_unix,milisegundos con salto de línea. El firmware admite fechas
de 2000 a 2099, y responde con un encabezado que muestra rtc=utc tras un ajuste
válido. El ajuste incluye la fracción de segundo enviada por el PC. La precisión
absoluta depende del reloj del PC, el transporte USB y la deriva del RTC.

El RTC interno usa el LSI de 32 kHz nominal. Después de reiniciar la placa se
requiere sincronizar de nuevo. El RTC no mantiene el tiempo en alimentación
exclusiva por VBAT con LSI. La gráfica sigue mostrando el tiempo del STM32
aunque el campo UTC esté vacío.

El firmware con sesiones añade sd=2 al encabezado. En reposo responde a
comandos de estado. El flujo RAW comienza al confirmar la apertura de una
sesión. Para los controles y mensajes SD, consulta [microSD](microsd.md).

La interfaz también puede visualizar el firmware anterior. Si recibe solamente
RAW,x,y,z, rotula el eje temporal como recepción en el PC.

Compila con STM32CubeIDE o ejecuta tools/build-headless.ps1 con la toolchain
configurada. Debug genera Debug/Banco_Pruebas.elf.
