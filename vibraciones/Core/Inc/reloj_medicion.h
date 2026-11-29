#ifndef RELOJ_MEDICION_H
#define RELOJ_MEDICION_H

#include "stm32h7xx_hal.h"
#include <stdbool.h>

bool Reloj_AjustarUTC(RTC_HandleTypeDef *rtc, const char *argumento);
bool Reloj_LeerUTC(RTC_HandleTypeDef *rtc, uint32_t *segundos, uint16_t *milisegundos);
bool Reloj_TieneUTC(void);

#endif
