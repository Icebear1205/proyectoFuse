#ifndef _BITMAP_UTILS_H_
#define _BITMAP_UTILS_H_

#include "disk_access.h"

// Marca con un 1(usado) en el bitmap de inodos. 
void marcar_inodo_usado(myfs_context *contexto, uint32_t indice);

// Marca con un 0(libre) en el bitmap de inodos.
void marcar_inodo_libre(myfs_context *contexto, uint32_t indice);

// Marca con un 1(usado) en el bitmap de datablocks. 
void marcar_datablock_usado(myfs_context *contexto, uint32_t indice);

// Marca con un 0(libre) en el bitmap de datablocks.
void marcar_datablock_libre(myfs_context *contexto, uint32_t indice);

#endif