#include "../../include/utils/bitmap_utils.h"
#include "../../include/utils/inode_utils.h"

#include <stddef.h>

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