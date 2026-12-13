#include "../../include/utils/datablock_utils.h"
#include "../../include/utils/bitmap_utils.h"
#include <stddef.h>


void obtener_datablock(myfs_context *contexto, uint32_t indice, uint8_t **datablock){
    // Comprobamos que el indice sea valido
    if (indice == 0 || indice >= contexto->sb->datablock_count){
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