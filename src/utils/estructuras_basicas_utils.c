#include "../../include/utils/estructuras_basicas_utils.h"
#include "../../include/utils/bitmap_utils.h"
#include <stddef.h>
#include <sys/stat.h>
#include <string.h>

void obtener_datablock(myfs_context *contexto, uint32_t indice, uint8_t **datablock){
    // Comprobamos que el indice sea valido
    if (indice == 0 || indice > contexto->sb->datablock_count){
        *datablock = NULL;
        return;
    }

    // Obtenemos la direccion del bloque de datos
    *datablock = contexto->datablock_table + (size_t)indice * contexto->sb->datablock_size;

    return;
}

void obtener_datablock_libre(myfs_context *contexto, inode *inodo, uint8_t **datablock){
    
    *datablock = NULL;

    // Comprobamos si quedan bloques de datos libres
    if (contexto->sb->free_datablock_count == 0){
        return;
    }

    // Comprobamos si el inodo admite mas bloques
    if (inodo->allocated_blocks >= DIRECT_POINTERS){
        return;
    }

    // Guardamos el indice del primer bloque libre
    uint32_t indice = contexto->sb->free_datablock_idx;

    // Obtenemos la direccion del bloque
    obtener_datablock(contexto, indice, datablock);

    if (*datablock == NULL){
        return;
    }

    // Marcamos el bloque como ocupado
    marcar_datablock_usado(contexto, indice);

    // Asociamos el bloque al inodo
    inodo->direct_pointer[inodo->allocated_blocks] = indice;

    // Incrementamos el numero de bloques asignados
    inodo->allocated_blocks++;

    return;
}

void obtener_dentry(myfs_context *contexto, inode *inodo, int indice, dentry **dent){

    *dent = NULL;

    // Comprobamos que el inodo sea un directorio
    if (!S_ISDIR(inodo->inode_mode)){
        return;
    }

    // Comprobamos que el indice sea valido
    if (indice < 0){
        return;
    }

    // Calculamos el puntero directo y la posicion
    uint32_t bloque = indice / contexto->dentries_per_datablock;
    uint32_t posicion = indice % contexto->dentries_per_datablock;

    // Comprobamos que el bloque este asignado
    if (bloque >= DIRECT_POINTERS || bloque >= inodo->allocated_blocks){
        return;
    }

    // Obtenemos la direccion del bloque de datos
    uint8_t *datablock = NULL;

    obtener_datablock(contexto, inodo->direct_pointer[bloque], &datablock);

    if (datablock == NULL){
        return;
    }

    // Obtenemos la direccion de la dentry
    *dent = &((dentry *)datablock)[posicion];

    return;
}

void obtener_dentry_libre(myfs_context *contexto, inode *inodo, dentry **dent){

    *dent = NULL;

    // Comprobamos que el inodo sea un directorio
    if (!S_ISDIR(inodo->inode_mode)){
        return;
    }

    // Calculamos el numero de dentries disponibles en los bloques asignados
    uint32_t total_dentries = inodo->allocated_blocks * contexto->dentries_per_datablock;

    // Buscamos una dentry libre
    for (uint32_t i = 0; i < total_dentries; i++){

        obtener_dentry(contexto, inodo, i, dent);

        if (*dent == NULL){
            return;
        }

        if ((*dent)->inode_idx == 0){
            return;
        }
    }

    *dent = NULL;

    // Reservamos un nuevo bloque de datos
    uint8_t *datablock = NULL;

    obtener_datablock_libre(contexto, inodo, &datablock);

    if (datablock == NULL){
        return;
    }

    // Inicializamos el contenido del nuevo bloque
    memset(datablock, 0, contexto->sb->datablock_size);

    // Obtenemos la primera dentry del nuevo bloque
    *dent = (dentry *)datablock;

    return;
}

void obtener_inodo(myfs_context *contexto, uint32_t indice, inode **inodo){
    // Comprobamos que el indice sea valido
    if (indice == 0 || indice > contexto->sb->inode_count){
        *inodo = NULL;
        return;
    }

    // Obtenemos la direccion del inodo
    *inodo = &contexto->inode_table[indice];

    return;
}

void obtener_inodo_raiz(myfs_context *contexto, inode **inodo){
    obtener_inodo(contexto,1,inodo);
    return;
}

uint32_t obtener_inodo_libre(myfs_context *contexto, inode **inodo){
    // Comprobamos si quedan inodos libres
    if (contexto->sb->free_inode_count == 0){
        *inodo = NULL;
        return 0;
    }

    // Guardamos el indice del primer inodo libre
    uint32_t indice = contexto->sb->free_inode_idx;

    // Obtenemos la direccion del inodo
    obtener_inodo(contexto, indice, inodo);

    // Comprobamos que se haya obtenido correctamente
    if (*inodo == NULL){
        return 0;
    }

    // Marcamos el inodo como ocupado
    marcar_inodo_usado(contexto, indice);

    return indice;
}