#ifndef _DATABLOCK_UTILS_H_
#define _DATABLOCK_UTILS_H_

#include "disk_access.h"

// Obtiene el datablock correspondiente al indice
void obtener_datablock(myfs_context *contexto, uint32_t indice, uint8_t **datablock);

// Obtiene el primer datablock libre.
void obtener_datablock_libre(myfs_context *contexto, inode *inodo, uint8_t **datablock);

#endif