#ifndef _ESTRUCTURAS_UTILS_H_
#define _ESTRUCTURAS_UTILS_H_

#include "disk_access.h"

// Obtiene el datablock correspondiente al indice
void obtener_datablock(myfs_context *contexto, uint32_t indice, uint8_t **datablock);

// Obtiene el primer datablock libre.
void obtener_datablock_libre(myfs_context *contexto, inode *inodo, uint8_t **datablock);

// Obtiene el dentry asociado al inodo
void obtener_dentry(myfs_context* contexto, inode *inodo, int indice, dentry **dent);

// Obtiene el primer dentry libre
void obtener_dentry_libre(myfs_context *contexto, inode *inodo, dentry **dent);

// Obtiene el inodo del correspondiente indice
void obtener_inodo(myfs_context *contexto, uint32_t indice, inode **inodo);

// Obtiene el inodo raiz
void obtener_inodo_raiz(myfs_context *contexto, inode **inodo);

// Obtiene el primer inodo libre
uint32_t obtener_inodo_libre(myfs_context *contexto, inode **inodo);

#endif