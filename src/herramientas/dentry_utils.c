#include "../../include/utils/dentry_utils.h"
#include "../../include/utils/datablock_utils.h"
#include <stddef.h>
#include <sys/stat.h>
#include <string.h>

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