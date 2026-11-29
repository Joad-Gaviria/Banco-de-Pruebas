#ifndef REGISTRO_SD_H
#define REGISTRO_SD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

bool RegistroSD_Iniciar(bool sensor_disponible);
bool RegistroSD_Agregar(const char *fila, size_t longitud);
bool RegistroSD_Sincronizar(uint32_t ahora);
void RegistroSD_Finalizar(void);
int RegistroSD_Mensaje(char *destino, size_t capacidad);

#endif
