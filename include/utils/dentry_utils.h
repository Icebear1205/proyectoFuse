#ifndef _DENTRY_UTILS_H_
#define _DENTRY_UTILS_H_

#include "disk_access.h"

// Obtiene el dentry asociado al inodo
void obtener_dentry(myfs_context* contexto, inode *inodo, int indice, dentry **dent);

// Obtiene el primer dentry libre
void obtener_dentry_libre(myfs_context *contexto, inode *inodo, dentry **dent);

#endif