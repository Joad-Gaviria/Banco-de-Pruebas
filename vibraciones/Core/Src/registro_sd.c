#include "registro_sd.h"
#include "main.h"
#include "disco_sd.h"
#include "ff.h"
#include <stdio.h>
#include <string.h>

#define SINCRONIZACION_MS 1000U
static const char cabecera[] = "x_g,y_g,z_g,secuencia,t_ms,utc\r\n";
static char bloque[4096];
static FATFS volumen;
static FIL archivo;

typedef enum { LISTA, ACTIVA, SOLO_USB, FINALIZADA, ERROR_SD } Estado;
static Estado estado;
static bool incompleta;
static uint32_t siguiente = 1U, escritas, filas, ultimo_sync;
static size_t usados;
static char nombre[13], temporal[13];
static const char *motivo;

static void CerrarUnidad(void)
{
  f_mount(NULL, "", 0);
  DiscoSD_Cerrar();
}

static const char *CrearArchivo(void)
{
  FRESULT montaje = f_mount(&volumen, "", 1);
  if (montaje != FR_OK)
  {
    return montaje == FR_NO_FILESYSTEM ? "formato" : "montaje";
  }

  FILINFO info;
  while (siguiente <= 999999U)
  {
    unsigned long numero = siguiente++;
    snprintf(nombre, sizeof(nombre), "AX%06lu.CSV", numero);
    FRESULT res = f_stat(nombre, &info);
    if (res == FR_OK)
    {
      continue;
    }
    if (res != FR_NO_FILE)
    {
      return "directorio";
    }
    snprintf(temporal, sizeof(temporal), "AX%06lu.TMP", numero);
    res = f_open(&archivo, temporal, FA_CREATE_NEW | FA_WRITE);
    if (res != FR_EXIST)
    {
      return res == FR_OK ? NULL : "crear";
    }
  }
  return "nombres";
}

bool RegistroSD_Iniciar(bool sensor_disponible)
{
  if (!sensor_disponible)
  {
    estado = ERROR_SD;
    motivo = "sin_sensor";
    return false;
  }

  motivo = CrearArchivo();
  if (motivo != NULL)
  {
    CerrarUnidad();
    estado = ERROR_SD;
    return false;
  }

  UINT n = 0;
  if (f_write(&archivo, cabecera, sizeof(cabecera) - 1U, &n) != FR_OK ||
      n != sizeof(cabecera) - 1U || f_sync(&archivo) != FR_OK)
  {
    f_close(&archivo);
    CerrarUnidad();
    estado = ERROR_SD;
    motivo = "escritura";
    return false;
  }

  escritas = filas = 0;
  usados = 0;
  incompleta = false;
  ultimo_sync = HAL_GetTick();
  estado = ACTIVA;
  return true;
}

static bool VolcarBloque(void)
{
  if (usados == 0U)
  {
    return true;
  }

  UINT n = 0;
  if (f_write(&archivo, bloque, (UINT)usados, &n) != FR_OK || n != usados)
  {
    return false;
  }
  escritas += filas;
  usados = filas = 0;
  return true;
}

static void ConservarTemporal(const char *error)
{
  f_close(&archivo);
  CerrarUnidad();
  estado = SOLO_USB;
  incompleta = true;
  motivo = error;
}

bool RegistroSD_Agregar(const char *fila, size_t longitud)
{
  if (estado != ACTIVA)
  {
    return false;
  }
  if (longitud > sizeof(bloque) - usados && !VolcarBloque())
  {
    ConservarTemporal("escritura");
    return true;
  }
  memcpy(bloque + usados, fila, longitud);
  usados += longitud;
  ++filas;
  return false;
}

bool RegistroSD_Sincronizar(uint32_t ahora)
{
  if (estado != ACTIVA || (ahora - ultimo_sync) < SINCRONIZACION_MS)
  {
    return false;
  }
  if (!VolcarBloque() || f_sync(&archivo) != FR_OK)
  {
    ConservarTemporal("escritura");
    return true;
  }
  ultimo_sync = HAL_GetTick();
  return false;
}

void RegistroSD_Finalizar(void)
{
  if (estado == ACTIVA)
  {
    bool volcado = VolcarBloque();
    FRESULT res = f_close(&archivo);
    incompleta = !volcado || res != FR_OK || f_rename(temporal, nombre) != FR_OK;
    CerrarUnidad();
  }
  estado = FINALIZADA;
}

int RegistroSD_Mensaje(char *destino, size_t capacidad)
{
  switch (estado)
  {
    case ACTIVA:
      return snprintf(destino, capacidad, "SD,activa,%s\r\n", nombre);
    case SOLO_USB:
      return snprintf(destino, capacidad, "SD,activa_sin_sd,%s,%s\r\n", nombre, motivo);
    case FINALIZADA:
      return snprintf(destino, capacidad, "SD,fin,%s,%lu,%s\r\n",
                      nombre, (unsigned long)escritas, incompleta ? "incompleta" : "ok");
    case ERROR_SD:
      return snprintf(destino, capacidad, "SD,error,%s\r\n", motivo);
    default:
      return snprintf(destino, capacidad, "SD,lista\r\n");
  }
}
