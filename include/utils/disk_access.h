#ifndef _DISK_ACCESS_H_
#define _DISK_ACCESS_H_

#include <stdint.h>

#include "estructuras_basicas/superblock.h"
#include "estructuras_basicas/inode.h"
#include "estructuras_basicas/dentry.h"

typedef struct {
    int backing_file_fd;
    superblock *sb;

    uint32_t inode_bitmap_size;
    uint8_t *inode_bitmap;
    uint32_t datablock_bitmap_size;
    uint8_t *datablock_bitmap;

    inode *inode_table;
    uint8_t *datablock_table;

    uint16_t dentries_per_datablock;
} myfs_context;

// Inicia el sistema de ficheros usando el backing_file
int myfs_context_init(myfs_context *context, const char *backing_file);

// Obtiene el inodo referenciado por el path(entrada) 
uint32_t obtener_inodo_path(myfs_context *contexto, const char *entrada, inode **inodo);

// Lee el fichero, y devuelve los bytes leidos.
uint32_t leer_fichero(myfs_context *contexto, inode *inodo, size_t size, off_t offset, char *buf);

// Escribe el en fichero y devuelve los bytes escritos
uint32_t escribir_fichero(myfs_context *contexto, inode *inodo, size_t size, off_t offset,const char *buf);

// Crea el fichero 
uint32_t crear_fichero(myfs_context *contexto, const char *entrada, mode_t mode, uid_t uid, gid_t gid, inode **inodo);

// Crea un nuevo fichero
void crear_directorio(myfs_context *context, const char *path, mode_t mode, uid_t uid, gid_t gid, inode **inod);

// Añade en el padre de path una dentry con el ultimo componente apuntando a inode_idx
// No toca link_count. Devuelve 0 o -ENOENT / -ENOTDIR / -ENAMETOOLONG / -EEXIST / -ENOSPC
int anadir_dentry(myfs_context *context, const char *path, uint32_t inode_idx);

// Quita del padre la dentry del ultimo componente de path (pone inode_idx = 0)
// No toca el inodo ni su link_count. Devuelve 0 o -ENOENT
int eliminar_dentry(myfs_context *context, const char *path);

// Libera los bloques de datos del inodo inode_idx y despues el propio inodo
void liberar_inode(myfs_context *context, uint32_t inode_idx);

// Cambia el tamaño del fichero (libera o reserva bloques). Devuelve 0, -EFBIG o -ENOSPC
int truncate_file(myfs_context *context, inode *inod, off_t size);

#endif