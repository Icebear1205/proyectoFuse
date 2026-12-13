#ifndef _BITMAP_UTILS_H_
#define _BITMAP_UTILS_H_

#include "disk_access.h"

// Update inode bitmap position idx to 1. Searches next position with 0 and stores it in the superblock
// Also updates superblock free inode counter. If no free inode index, free_inode_idx set to 0
void marcar_inodo_usado(myfs_context *contexto, uint32_t indice);

// Update inode bitmap position idx to 0. If necessary, registers position idx as next free inode index in superblock
// Also updates superblock free inode counter
void marcar_inodo_libre(myfs_context *contexto, uint32_t indice);

// Update datablock bitmap position idx to 1. Searches next position with 0 and stores it in the superblock
// Also updates superblock free datablock counter. If no free datablock index, free_datablock_idx set to 0
void marcar_datablock_usado(myfs_context *contexto, uint32_t indice);

// Update datablock bitmap position idx to 0. If necessary, registers position idx as next free datablock index in superblock
// Also updates superblock free datablock counter
void marcar_datablock_libre(myfs_context *contexto, uint32_t indice);

#endif