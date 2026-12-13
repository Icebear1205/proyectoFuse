#ifndef _DATABLOCK_UTILS_H_
#define _DATABLOCK_UTILS_H_

#include "disk_access.h"

// Get datablock by its index idx.
// If found *datablock points to datablock, else *datablock points to NULL
void obtener_datablock(myfs_context *contexto, uint32_t indice, uint8_t **datablock);

// Get free datablock for inode inod. Allocates it to pointer in inode inod
// *datablock points to new datablock, unless the was no free datablock left or inode had already allocated its pointers. Then *datablock points to NULL
void obtener_datablock_libre(myfs_context *contexto, inode *inodo, uint8_t **datablock);

#endif