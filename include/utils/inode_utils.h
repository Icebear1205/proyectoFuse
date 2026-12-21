#ifndef _INODE_UTILS_H_
#define _INODE_UTILS_H_

#include "disk_access.h"

// Obtiene el inodo del correspondiente indice
void obtener_inodo(myfs_context *contexto, uint32_t indice, inode **inodo);

// Obtiene el inodo raiz
void obtener_inodo_raiz(myfs_context *contexto, inode **inodo);

// Obtiene el primer inodo libre
uint32_t obtener_inodo_libre(myfs_context *contexto, inode **inodo);

#endif