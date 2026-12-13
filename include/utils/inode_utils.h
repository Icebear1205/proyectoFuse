#ifndef _INODE_UTILS_H_
#define _INODE_UTILS_H_

#include "disk_access.h"

// Get inode by its index idx
// If found *inod points to inode, else, it points to NULL
void obtener_inodo(myfs_context *contexto, int indice, inode **inodo);

// Get root dir inode
// *inod points to root dir inode. Should never fail
void obtener_inodo_raiz(myfs_context *contexto, inode **inodo);

// Get free inode
// Return free inode index, unless there are no free inodes left, then it returns 0 and *inod points to NULL
uint32_t obtener_inodo_libre(myfs_contexto *context, inode **inodo)

#endif