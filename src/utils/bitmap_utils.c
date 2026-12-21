#include "../../include/utils/bitmap_utils.h"


static int bit_ocupado(const uint8_t *bitmap, uint32_t indice)
{
    uint32_t byte = indice / 8;
    uint32_t bit = 7 - (indice % 8);

    return (bitmap[byte] >> bit) & 1;
}

void marcar_inodo_usado(myfs_context *contexto, uint32_t indice){
    // Comprobamos que el indice sea valido
    if (indice == 0 || indice > contexto->sb->inode_count) {
        return;
    }

    // Comprobamos si ya esta ocupado
    if (bit_ocupado(contexto->inode_bitmap, indice)) {
        return;
    }

    uint32_t byte = indice / 8;
    uint32_t bit = 7 - (indice % 8);

    //Marcamos nodo como ocupado
    contexto->inode_bitmap[byte] |= (1 << bit);
    
    contexto->sb->free_inode_count--;
    
    contexto->sb->free_inode_idx = 0;
    //buscamos siguiente inodo libre
    for (uint32_t i = 1; i <= contexto->sb->inode_count; i++) {
        if (!bit_ocupado(contexto->inode_bitmap, i)) {
            contexto->sb->free_inode_idx = i;
            break;
        }
    }
    return;
}

void marcar_inodo_libre(myfs_context *contexto, uint32_t indice){
    // Comprobamos que el indice sea valido
    if (indice == 0 || indice > contexto->sb->inode_count) {
        return;
    }

    // Comprobamos si ya esta libre
    if (!bit_ocupado(contexto->inode_bitmap, indice)) {
        return;
    }

    uint32_t byte = indice / 8;
    uint32_t bit = 7 - (indice % 8);

    //Marcamos nodo como libre
    contexto->inode_bitmap[byte] &= ~(1 << bit);
    
    contexto->sb->free_inode_count++;
    
    if (contexto->sb->free_inode_idx == 0 || indice <= contexto->sb->free_inode_idx){
        contexto->sb->free_inode_idx = indice;
    }
    
    return;
}

//Las funciones para datablocks siguen la misma logica que las de inodos.
void marcar_datablock_usado(myfs_context *contexto, uint32_t indice){
    if (indice == 0 || indice > contexto->sb->datablock_count) {
        return;
    }

    if (bit_ocupado(contexto->datablock_bitmap, indice)) {
        return;
    }

    uint32_t byte = indice / 8;
    uint32_t bit = 7 - (indice % 8);

    contexto->datablock_bitmap[byte] |= (1 << bit);

    contexto->sb->free_datablock_count--;

    contexto->sb->free_datablock_idx = 0;

    for (uint32_t i = 1; i <= contexto->sb->datablock_count; i++) {
        if (!bit_ocupado(contexto->datablock_bitmap, i)) {
            contexto->sb->free_datablock_idx = i;
            break;
        }
    }

    return;
}

void marcar_datablock_libre(myfs_context *contexto, uint32_t indice){
    if (indice == 0 || indice > contexto->sb->datablock_count) {
        return;
    }

    if (!bit_ocupado(contexto->datablock_bitmap, indice)) {
        return;
    }

    uint32_t byte = indice / 8;
    uint32_t bit = 7 - (indice % 8);

    contexto->datablock_bitmap[byte] &= ~(1 << bit);

    contexto->sb->free_datablock_count++;

    if (contexto->sb->free_datablock_idx == 0 || indice <= contexto->sb->free_datablock_idx){
        contexto->sb->free_datablock_idx = indice;
    }

    return;
}
