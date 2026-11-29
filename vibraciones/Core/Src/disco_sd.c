#include "main.h"
#include "ff.h"
#include "diskio.h"
#include "disco_sd.h"
#include "reloj_medicion.h"
#include <string.h>

#define SD_TIMEOUT_MS 1500U
#define SD_TAM_SECTOR 512U
#define SD_SECTORES_DMA 8U

typedef enum { DMA_PENDIENTE, DMA_OK, DMA_ERROR } EstadoDMA;
static volatile EstadoDMA resultado_dma;
static __ALIGNED(32) uint8_t bloque_dma[SD_SECTORES_DMA * SD_TAM_SECTOR];

extern SD_HandleTypeDef hsd1;
extern RTC_HandleTypeDef hrtc;
static DSTATUS estado = STA_NOINIT;

static DRESULT EsperarTarjeta(void)
{
  uint32_t inicio = HAL_GetTick();
  do
  {
    HAL_SD_CardStateTypeDef tarjeta = HAL_SD_GetCardState(&hsd1);
    if (tarjeta == HAL_SD_CARD_TRANSFER)
    {
      return RES_OK;
    }
    if (tarjeta == HAL_SD_CARD_ERROR)
    {
      break;
    }
  } while ((HAL_GetTick() - inicio) < SD_TIMEOUT_MS);
  return RES_ERROR;
}

DSTATUS disk_initialize(BYTE unidad)
{
  if (unidad != 0)
  {
    return STA_NOINIT;
  }

  hsd1.Instance = SDMMC1;
  hsd1.Init.ClockEdge = SDMMC_CLOCK_EDGE_RISING;
  hsd1.Init.ClockPowerSave = SDMMC_CLOCK_POWER_SAVE_DISABLE;
  hsd1.Init.BusWide = SDMMC_BUS_WIDE_4B;
  hsd1.Init.HardwareFlowControl = SDMMC_HARDWARE_FLOW_CONTROL_DISABLE;
  hsd1.Init.ClockDiv = 8;

  estado = HAL_SD_Init(&hsd1) == HAL_OK ? 0 : STA_NOINIT;
  return estado;
}

DSTATUS disk_status(BYTE unidad)
{
  return unidad == 0 ? estado : STA_NOINIT;
}

static DRESULT Transferir(BYTE unidad, BYTE *destino, const BYTE *origen,
                          DWORD sector, UINT cantidad)
{
  if (unidad != 0 || cantidad == 0U)
  {
    return RES_PARERR;
  }
  if (estado != 0)
  {
    return RES_NOTRDY;
  }

  bool cache = (SCB->CCR & SCB_CCR_DC_Msk) != 0U;
  while (cantidad != 0U)
  {
    UINT sectores = cantidad > SD_SECTORES_DMA ? SD_SECTORES_DMA : cantidad;
    uint32_t bytes = sectores * SD_TAM_SECTOR;
    resultado_dma = DMA_PENDIENTE;
    HAL_StatusTypeDef inicio;
    if (origen != NULL)
    {
      memcpy(bloque_dma, origen, bytes);
      if (cache)
      {
        SCB_CleanDCache_by_Addr((uint32_t *)bloque_dma, (int32_t)bytes);
      }
      inicio = HAL_SD_WriteBlocks_DMA(&hsd1, bloque_dma, sector, sectores);
    }
    else
    {
      if (cache)
      {
        SCB_CleanInvalidateDCache_by_Addr((uint32_t *)bloque_dma, (int32_t)bytes);
      }
      inicio = HAL_SD_ReadBlocks_DMA(&hsd1, bloque_dma, sector, sectores);
    }

    uint32_t espera = HAL_GetTick();
    while (inicio == HAL_OK && resultado_dma == DMA_PENDIENTE &&
           (HAL_GetTick() - espera) < SD_TIMEOUT_MS)
    {
      // SysTick y PendSV mantienen la adquisición durante la transferencia.
    }
    if (inicio != HAL_OK || resultado_dma != DMA_OK || EsperarTarjeta() != RES_OK)
    {
      HAL_SD_Abort(&hsd1);
      return RES_ERROR;
    }

    if (destino != NULL)
    {
      if (cache)
      {
        SCB_InvalidateDCache_by_Addr((uint32_t *)bloque_dma, (int32_t)bytes);
      }
      memcpy(destino, bloque_dma, bytes);
      destino += bytes;
    }
    else
    {
      origen += bytes;
    }
    sector += sectores;
    cantidad -= sectores;
  }
  return RES_OK;
}

DRESULT disk_read(BYTE unidad, BYTE *datos, DWORD sector, UINT cantidad)
{
  return Transferir(unidad, datos, NULL, sector, cantidad);
}

DRESULT disk_write(BYTE unidad, const BYTE *datos, DWORD sector, UINT cantidad)
{
  return Transferir(unidad, NULL, datos, sector, cantidad);
}

void HAL_SD_TxCpltCallback(SD_HandleTypeDef *sd)
{
  if (sd == &hsd1)
  {
    resultado_dma = DMA_OK;
  }
}

void HAL_SD_RxCpltCallback(SD_HandleTypeDef *sd)
{
  if (sd == &hsd1)
  {
    resultado_dma = DMA_OK;
  }
}

void HAL_SD_ErrorCallback(SD_HandleTypeDef *sd)
{
  if (sd == &hsd1)
  {
    resultado_dma = DMA_ERROR;
  }
}

DRESULT disk_ioctl(BYTE unidad, BYTE comando, void *datos)
{
  if (unidad != 0)
  {
    return RES_PARERR;
  }
  if (estado != 0)
  {
    return RES_NOTRDY;
  }

  HAL_SD_CardInfoTypeDef info;
  switch (comando)
  {
    case CTRL_SYNC:
      return EsperarTarjeta();
    case GET_SECTOR_COUNT:
      HAL_SD_GetCardInfo(&hsd1, &info);
      *(DWORD *)datos = info.LogBlockNbr;
      return RES_OK;
    case GET_SECTOR_SIZE:
      HAL_SD_GetCardInfo(&hsd1, &info);
      *(WORD *)datos = (WORD)info.LogBlockSize;
      return RES_OK;
    case GET_BLOCK_SIZE:
      *(DWORD *)datos = 1;
      return RES_OK;
    default:
      return RES_PARERR;
  }
}

DWORD get_fattime(void)
{
  RTC_TimeTypeDef hora;
  RTC_DateTypeDef fecha;
  // El muestreo también lee los registros sombra del RTC como un par.
  uint32_t interrupciones = __get_PRIMASK();
  __disable_irq();
  bool valida = Reloj_TieneUTC() &&
                HAL_RTC_GetTime(&hrtc, &hora, RTC_FORMAT_BIN) == HAL_OK &&
                HAL_RTC_GetDate(&hrtc, &fecha, RTC_FORMAT_BIN) == HAL_OK;
  __set_PRIMASK(interrupciones);
  if (!valida)
  {
    return ((DWORD)1 << 21) | ((DWORD)1 << 16);  // 1980-01-01.
  }
  return ((DWORD)(fecha.Year + 20U) << 25) | ((DWORD)fecha.Month << 21) |
         ((DWORD)fecha.Date << 16) | ((DWORD)hora.Hours << 11) |
         ((DWORD)hora.Minutes << 5) | ((DWORD)hora.Seconds / 2U);
}

void DiscoSD_Cerrar(void)
{
  if (hsd1.Instance == SDMMC1)
  {
    HAL_SD_DeInit(&hsd1);
  }
  estado = STA_NOINIT;
}
