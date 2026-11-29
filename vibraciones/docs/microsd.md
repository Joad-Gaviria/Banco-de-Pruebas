# Sesiones en microSD

La ranura integrada de la WeAct MiniSTM32H723 está cableada a SDMMC1 en
modo de cuatro bits. [WeAct, configuración oficial](https://github.com/WeActStudio/WeActStudio.MiniSTM32H723/blob/master/Examples/04-SD_Test/04-SD_Test.ioc)

| Señal | Pin |
|---|---|
| DAT0 | PC8 |
| DAT1 | PC9 |
| DAT2 | PC10 |
| DAT3 | PC11 |
| CLK | PC12 |
| CMD | PD2 |

## Uso desde Python

1. Inserta una tarjeta FAT32 y conecta la WeAct. En reposo el STM32 responde
   al visor y deja la adquisición en espera.
2. Pulsa **Iniciar sesión**. El firmware monta la tarjeta, crea y sincroniza
   un archivo AXnnnnnn.TMP, y confirma el inicio. Luego lee el acelerómetro
   y registra filas con XYZ en g, secuencia, reloj del STM32 y UTC si existe.
3. Pulsa **Finalizar sesión**. El firmware detiene el muestreo, guarda lo
   pendiente, cierra el archivo y renombra el temporal a AXnnnnnn.CSV. Espera
   la confirmación de cierre antes de retirar la tarjeta.

El visor va escribiendo un segundo archivo bajo AtlasX/Banco_Pruebas/Sesiones
dentro de tu carpeta de usuario. Cada conexión que recibe una sesión activa
abre su propio segmento. Tras un cierre confirmado, el segmento queda como
CSV. El sufijo parcial.csv identifica una copia con saltos o un recuento
distinto al de la microSD.

## Recuperación e integridad

- La microSD se sincroniza aproximadamente cada segundo y el PC vacía su copia
  con el mismo intervalo. Un corte de alimentación puede dejar un TMP y un
  csv.part. Ambos conservan las filas que alcanzaron a escribirse. Para
  analizarlos, abre una copia y usa únicamente las filas completas.
- Si falla el enlace USB y la placa conserva alimentación, la grabación de
  la microSD continúa. El visor conserva el segmento local como csv.part.
  Al reconectar, el firmware informa el estado vigente y permite finalizar.
- Si la SD falla una vez iniciada la sesión, el temporal queda en la
  tarjeta y el visor puede seguir recibiendo y guardando lecturas por USB.
- Un búfer acotado desacopla la lectura en PendSV de las escrituras FatFs.
  La transferencia de sectores usa IDMA de SDMMC1 y puede demorar la entrega
  en vivo. Saltos de secuencia indican intervalos sin datos. Las lecturas I2C
  fallidas tampoco se inventan.

## Protocolo

    CMD:INICIAR
    SD,activa,AX000001.CSV
    RAW,0.00984,-0.00804,0.94446,1,430,1795968000.123
    CMD:FINALIZAR
    SD,fin,AX000001.CSV,1,ok

CMD:ESTADO devuelve el encabezado BOOT con sd=2 y el estado SD vigente.
SD,lista indica reposo inicial. SD,error,motivo indica fallo al abrir.
SD,activa_sin_sd,nombre,motivo indica que la adquisición continúa con USB.
Un cierre con problemas de microSD indica incompleta en el último campo.

La tarjeta se inicializa bajo demanda en disco_sd.c. La configuración
actual mantiene esa función fuera del arranque. Las operaciones de FatFs
usan el hilo principal y la adquisición usa interrupciones.
