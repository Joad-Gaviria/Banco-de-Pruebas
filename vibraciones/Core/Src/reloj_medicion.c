#include "reloj_medicion.h"

#include <stdlib.h>

#define EPOCH_2000 946684800UL
#define EPOCH_2100 4102444800UL
#define SEGUNDOS_DIA 86400UL

static const uint8_t dias_mes[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
static bool utc_valida;
// El calendario se escribe a segundos enteros; el ajuste conserva la fase enviada por el PC.
static int32_t ajuste_ms;

static uint32_t DiasMes(uint32_t anio, uint32_t mes)
{
  return dias_mes[mes - 1U] + (mes == 2U && anio % 4U == 0U);
}

static void DescomponerUTC(uint32_t segundos, RTC_DateTypeDef *fecha, RTC_TimeTypeDef *hora)
{
  uint32_t desde_2000 = segundos - EPOCH_2000;
  uint32_t dias = desde_2000 / SEGUNDOS_DIA;
  uint32_t resto = desde_2000 % SEGUNDOS_DIA;

  hora->Hours = resto / 3600U;
  hora->Minutes = (resto / 60U) % 60U;
  hora->Seconds = resto % 60U;
  fecha->WeekDay = (dias + 5U) % 7U + 1U;  // 01/01/2000 fue sábado.

  uint32_t anio = 0U;
  for (uint32_t duracion = 366U; dias >= duracion; duracion = 365U + (anio % 4U == 0U))
  {
    dias -= duracion;
    ++anio;
  }
  uint32_t mes = 1U;
  while (dias >= DiasMes(anio, mes))
  {
    dias -= DiasMes(anio, mes);
    ++mes;
  }

  fecha->Year = anio;
  fecha->Month = mes;
  fecha->Date = dias + 1U;
}

static bool LeerCalendario(RTC_HandleTypeDef *rtc, uint64_t *epoch_ms)
{
  RTC_TimeTypeDef hora;
  RTC_DateTypeDef fecha;
  // La lectura de la fecha libera los registros sombra bloqueados al leer la hora.
  if (HAL_RTC_GetTime(rtc, &hora, RTC_FORMAT_BIN) != HAL_OK ||
      HAL_RTC_GetDate(rtc, &fecha, RTC_FORMAT_BIN) != HAL_OK ||
      fecha.Month < 1U || fecha.Month > 12U || fecha.Year > 99U ||
      fecha.Date < 1U || fecha.Date > DiasMes(fecha.Year, fecha.Month) ||
      hora.SubSeconds > hora.SecondFraction)
  {
    return false;
  }

  uint32_t dias = 365U * fecha.Year + (fecha.Year + 3U) / 4U + fecha.Date - 1U;
  for (uint32_t mes = 1U; mes < fecha.Month; ++mes)
  {
    dias += DiasMes(fecha.Year, mes);
  }
  uint32_t segundos = EPOCH_2000 + dias * SEGUNDOS_DIA +
                      hora.Hours * 3600U + hora.Minutes * 60U + hora.Seconds;
  uint32_t fraccion_ms = 1000U * (hora.SecondFraction - hora.SubSeconds) /
                         (hora.SecondFraction + 1U);
  *epoch_ms = (uint64_t)segundos * 1000U + fraccion_ms;
  return true;
}

bool Reloj_AjustarUTC(RTC_HandleTypeDef *rtc, const char *argumento)
{
  char *separador;
  char *final;

  if (*argumento < '0' || *argumento > '9')
  {
    return false;
  }
  unsigned long segundos = strtoul(argumento, &separador, 10);
  if (*separador != ',' || separador[1] < '0' || separador[1] > '9' ||
      segundos < EPOCH_2000 || segundos >= EPOCH_2100)
  {
    return false;
  }
  unsigned long ms = strtoul(separador + 1, &final, 10);
  if (*final != '\0' || ms > 999UL)
  {
    return false;
  }

  RTC_DateTypeDef fecha = {0};
  RTC_TimeTypeDef hora = {0};
  DescomponerUTC(segundos, &fecha, &hora);
  uint64_t calendario_ms;
  uint64_t base_ms = (uint64_t)segundos * 1000U;
  utc_valida = false;
  if (HAL_RTC_SetTime(rtc, &hora, RTC_FORMAT_BIN) != HAL_OK ||
      HAL_RTC_SetDate(rtc, &fecha, RTC_FORMAT_BIN) != HAL_OK ||
      !LeerCalendario(rtc, &calendario_ms) ||
      calendario_ms < base_ms || calendario_ms >= base_ms + 2000U)
  {
    return false;
  }
  ajuste_ms = (int32_t)ms - (int32_t)(calendario_ms - base_ms);
  utc_valida = true;
  return true;
}

bool Reloj_LeerUTC(RTC_HandleTypeDef *rtc, uint32_t *segundos, uint16_t *milisegundos)
{
  uint64_t calendario_ms;
  if (!utc_valida || !LeerCalendario(rtc, &calendario_ms))
  {
    return false;
  }
  int64_t utc_ms = (int64_t)calendario_ms + ajuste_ms;
  if (utc_ms < (int64_t)EPOCH_2000 * 1000 || utc_ms >= (int64_t)EPOCH_2100 * 1000)
  {
    utc_valida = false;
    return false;
  }
  *segundos = (uint32_t)(utc_ms / 1000);
  *milisegundos = (uint16_t)(utc_ms % 1000);
  return true;
}

bool Reloj_TieneUTC(void)
{
  return utc_valida;
}
