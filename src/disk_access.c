
#include "../include/disk_access.h"
#include "../../include/utils/inode_utils.h"
#include <stddef.h>
#include <sys/stat.h>
#include <string.h>
#include <errno.h>

uint32_t obtener_inodo_path(myfs_context *contexto, const char *entrada, inode **inodo){
    *inodo = NULL;
    inode* actual = NULL;
    uint32_t indice = 1;

    if (entrada==NULL || entrada[0] != '/') return 0;
    
    obtener_inodo_raiz(contexto,&actual);
    if (actual==NULL) return 0;
    
    saltar_barras(&entrada);
    
    while(*entrada != '\0'){
        char auxiliar[MAX_DENTRY_NAME_LENGTH];
        int encontrado = 0;

        if (!S_ISDIR(actual->inode_mode))return 0;

        if (dentry_actual(auxiliar,MAX_DENTRY_NAME_LENGTH,entrada)==-1) return 0;
        
        int dentries_en_inodo = actual->allocated_blocks * contexto->dentries_per_datablock;
        
        for (int i=0;i<dentries_en_inodo;i++){
            dentry *dent = NULL;
            obtener_dentry(contexto,actual,i,&dent);

            
            if (dent==NULL) return 0;
            if (dent->inode_idx == 0) continue;
            if (strcmp(dent->name,auxiliar)==0){
                obtener_inodo(contexto,dent->inode_idx,&actual);
                if (actual==NULL) return 0;
                encontrado = 1;
                indice=dent->inode_idx;
                break;
            }
        }
        
        if (encontrado==0)return 0;
        entrada+=strlen(auxiliar);
        saltar_barras(&entrada);
    }
    
    *inodo = actual;
    return indice;
}


uint32_t read_file(myfs_context *contexto, inode *inodo, size_t size, off_t offset, char *buf){
    if (!S_ISREG(inodo->inode_mode)) return -ENOENT;

    if (offset < 0) return 0;
}