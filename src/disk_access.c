
#include "../include/disk_access.h"
#include "../include/utils/inode_utils.h"
#include "../include/utils/bitmap_utils.h"
#include "../include/utils/datablock_utils.h"
#include "../include/utils/dentry_utils.h"
#include "../include/utils/path_utils.h"

#include <stddef.h>
#include <stdint.h>
#include <limits.h>
#include <time.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <unistd.h>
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


uint32_t leer_fichero(myfs_context *contexto, inode *inodo, size_t size, off_t offset, char *buf){
    if (!S_ISREG(inodo->inode_mode)) return 0;

    if (offset < 0 || offset >= inodo->file_size) return 0;

    if (size >  (size_t)inodo->file_size - offset){
        size = inodo->file_size - offset;
    }

    uint32_t bytes_leidos = 0;
    uint32_t tam_bloque = contexto->sb->datablock_size;

    while(bytes_leidos < size){
        uint32_t bloque = offset / tam_bloque;
        uint32_t desplazamiento = offset % tam_bloque;

        if (bloque >= inodo->allocated_blocks || bloque >= DIRECT_POINTERS) break;
        

        uint8_t *datablock = NULL;

        obtener_datablock(contexto,inodo->direct_pointer[bloque],&datablock);

        if (datablock == NULL) break;

        uint32_t bytes_copia = tam_bloque - desplazamiento;

        if (bytes_copia > size - bytes_leidos){
            bytes_copia = size - bytes_leidos;
        }

        memcpy(buf + bytes_leidos, datablock + desplazamiento, bytes_copia);

        
        bytes_leidos += bytes_copia;
        offset += bytes_copia;
        
    }

    return bytes_leidos;
}

uint32_t escribir_fichero(myfs_context *contexto, inode *inodo, size_t size, off_t offset,const char *buf){
    if (!S_ISREG(inodo->inode_mode)) return 0;
    if (offset < 0 || size == 0) return 0;

    uint32_t tam_bloque = contexto->sb->datablock_size;
    uint32_t tam_maximo = DIRECT_POINTERS * tam_bloque;

    if (offset >= tam_maximo) return 0;

    if (size >  (size_t)(tam_maximo - offset)){
        size = tam_maximo - offset;
    }

    uint32_t bytes_escritos = 0;

    while(bytes_escritos < size){
        uint32_t bloque = offset / tam_bloque;
        uint32_t desplazamiento = offset % tam_bloque;

        uint8_t *datablock = NULL;

        while (bloque >= inodo->allocated_blocks){
            obtener_datablock_libre(contexto,inodo,&datablock);

            if (datablock == NULL) return bytes_escritos;

            memset(datablock,0,tam_bloque);
        }

        if (datablock == NULL) obtener_datablock(contexto,inodo->direct_pointer[bloque],&datablock);
        if (datablock == NULL) break;

        uint32_t bytes_copia = tam_bloque - desplazamiento;

        if (bytes_copia > size - bytes_escritos){
            bytes_copia = size - bytes_escritos;
        }
        
        memcpy(datablock + desplazamiento,buf + bytes_escritos,bytes_copia);
        bytes_escritos += bytes_copia;
        offset += bytes_copia;

        if (offset > inodo->file_size){
            inodo->file_size = offset;
        }
    }
    return bytes_escritos;
}

uint32_t crear_fichero(myfs_context *contexto, const char *entrada, mode_t mode, uid_t uid, gid_t gid, inode **inodo){

    *inodo = NULL;

    char nombre[MAX_DENTRY_NAME_LENGTH];

    if (nombre_de_fichero(nombre,sizeof(nombre),entrada) != 0) return 0;

    if (nombre[0] == '\0') return 0;

    
    if (strlen(entrada) >= PATH_MAX) return 0;

    char ruta_padre[PATH_MAX];

    strcpy(ruta_padre,entrada);
    eliminar_nombre_fichero(ruta_padre);

    
    inode *padre = NULL;

    if (obtener_inodo_path(contexto,ruta_padre,&padre) == 0) return 0;

    if (!S_ISDIR(padre->inode_mode)) return 0;

   
    uint32_t indice = obtener_inodo_libre(contexto,inodo);

    if (indice == 0) return 0;

    
    dentry *dent = NULL;

    obtener_dentry_libre(contexto,padre,&dent);

    if (dent == NULL){
        marcar_inodo_libre(contexto,indice);
        *inodo = NULL;
        return 0;
    }

    
    memset(*inodo,0,sizeof(inode));

    (*inodo)->inode_mode = mode;
    (*inodo)->inode_uid = uid;
    (*inodo)->inode_gid = gid;
    (*inodo)->inode_link_count = 1;

    
    struct timespec ahora = {0};

    clock_gettime(CLOCK_REALTIME,&ahora);

    (*inodo)->inode_atime = ahora;
    (*inodo)->inode_mtime = ahora;
    (*inodo)->inode_ctime = ahora;

    
    strcpy(dent->name,nombre);
    dent->inode_idx = indice;

    return indice;
}

void crear_directorio(myfs_context *contexto, const char *entrada, mode_t mode, uid_t uid, gid_t gid, inode **inodo){

    *inodo = NULL;

    
    if (entrada == NULL || entrada[0] != '/') return;
    if (strlen(entrada) >= PATH_MAX) return;

    
    char nombre[MAX_DENTRY_NAME_LENGTH];

    if (nombre_de_fichero(nombre,sizeof(nombre),entrada) != 0) return;

    if (nombre[0] == '\0') return;
    if (strcmp(nombre,".") == 0 || strcmp(nombre,"..") == 0) return;

  
    char ruta_padre[PATH_MAX];

    strcpy(ruta_padre,entrada);
    eliminar_nombre_fichero(ruta_padre);


    inode *padre = NULL;

    uint32_t indice_padre = obtener_inodo_path(contexto,ruta_padre,&padre);

    if (indice_padre == 0) return;
    if (!S_ISDIR(padre->inode_mode)) return;


    uint32_t indice = obtener_inodo_libre(contexto,inodo);

    if (indice == 0) return;

    
    memset(*inodo,0,sizeof(inode));

    (*inodo)->inode_mode = mode;
    (*inodo)->inode_uid = uid;
    (*inodo)->inode_gid = gid;
    (*inodo)->inode_link_count = 2;

   
    uint8_t *datablock = NULL;

    obtener_datablock_libre(contexto,*inodo,&datablock);

    if (datablock == NULL){
        memset(*inodo,0,sizeof(inode));
        marcar_inodo_libre(contexto,indice);
        *inodo = NULL;
        return;
    }

   
    memset(datablock,0,contexto->sb->datablock_size);

   
    dentry *dent = NULL;

    obtener_dentry_libre(contexto,padre,&dent);

    if (dent == NULL){
        marcar_datablock_libre(contexto,(*inodo)->direct_pointer[0]);
        memset(*inodo,0,sizeof(inode));
        marcar_inodo_libre(contexto,indice);
        *inodo = NULL;
        return;
    }

  
    dentry *entradas = (dentry *)datablock;

    strcpy(entradas[0].name,".");
    entradas[0].inode_idx = indice;

    strcpy(entradas[1].name,"..");
    entradas[1].inode_idx = indice_padre;

  
    struct timespec ahora = {0};

    clock_gettime(CLOCK_REALTIME,&ahora);

    (*inodo)->inode_atime = ahora;
    (*inodo)->inode_mtime = ahora;
    (*inodo)->inode_ctime = ahora;

   
    strcpy(dent->name,nombre);
    dent->inode_idx = indice;

    return;
}

int myfs_context_init(myfs_context *contexto, const char *backing_file){

    memset(contexto,0,sizeof(myfs_context));
    contexto->backing_file_fd = -1;

    contexto->backing_file_fd = open(backing_file,O_RDWR);

    if (contexto->backing_file_fd == -1) return -1;

    struct stat informacion;

    if (fstat(contexto->backing_file_fd,&informacion) == -1){
        close(contexto->backing_file_fd);
        contexto->backing_file_fd = -1;
        return -1;
    }


    if (!S_ISREG(informacion.st_mode) ||
        informacion.st_size < (off_t)sizeof(superblock) ||
        (uintmax_t)informacion.st_size > SIZE_MAX){

        close(contexto->backing_file_fd);
        contexto->backing_file_fd = -1;
        return -1;
    }

    size_t tam_imagen = informacion.st_size;

    void *memoria = mmap(
        NULL,
        tam_imagen,
        PROT_READ | PROT_WRITE,
        MAP_SHARED,
        contexto->backing_file_fd,
        0
    );

    if (memoria == MAP_FAILED){
        close(contexto->backing_file_fd);
        contexto->backing_file_fd = -1;
        return -1;
    }

    uint8_t *base = memoria;

    contexto->sb = (superblock *)base;


    if (contexto->sb->datablock_size != 4096){
        munmap(memoria,tam_imagen);
        close(contexto->backing_file_fd);
        memset(contexto,0,sizeof(myfs_context));
        contexto->backing_file_fd = -1;
        return -1;
    }

  
    if (contexto->sb->inode_count == 0 ||
        contexto->sb->datablock_count == 0 ||
        contexto->sb->free_inode_count >= contexto->sb->inode_count ||
        contexto->sb->free_datablock_count >= contexto->sb->datablock_count){

        munmap(memoria,tam_imagen);
        close(contexto->backing_file_fd);
        memset(contexto,0,sizeof(myfs_context));
        contexto->backing_file_fd = -1;
        return -1;
    }


    contexto->inode_bitmap_size =
        contexto->sb->inode_count / 8 + 1;

    contexto->datablock_bitmap_size =
        contexto->sb->datablock_count / 8 + 1;


    uint64_t tam_tabla_inodos =
        ((uint64_t)contexto->sb->inode_count + 1) *
        sizeof(inode);

    uint64_t tam_tabla_datablocks =
        ((uint64_t)contexto->sb->datablock_count + 1) *
        contexto->sb->datablock_size;

 
    uint64_t fin_bitmap_inodos =
        (uint64_t)contexto->sb->inode_bitmap_start +
        contexto->inode_bitmap_size;

    uint64_t fin_bitmap_datablocks =
        (uint64_t)contexto->sb->datablock_bitmap_start +
        contexto->datablock_bitmap_size;

    uint64_t fin_tabla_inodos =
        (uint64_t)contexto->sb->inode_table +
        tam_tabla_inodos;

    uint64_t fin_tabla_datablocks =
        (uint64_t)contexto->sb->datablock_table +
        tam_tabla_datablocks;


    if (fin_bitmap_inodos > tam_imagen ||
        fin_bitmap_datablocks > tam_imagen ||
        fin_tabla_inodos > tam_imagen ||
        fin_tabla_datablocks > tam_imagen){

        munmap(memoria,tam_imagen);
        close(contexto->backing_file_fd);
        memset(contexto,0,sizeof(myfs_context));
        contexto->backing_file_fd = -1;
        return -1;
    }

    if (contexto->sb->inode_bitmap_start < sizeof(superblock) ||
        contexto->sb->datablock_bitmap_start < fin_bitmap_inodos ||
        contexto->sb->inode_table < fin_bitmap_datablocks ||
        contexto->sb->datablock_table < fin_tabla_inodos){

        munmap(memoria,tam_imagen);
        close(contexto->backing_file_fd);
        memset(contexto,0,sizeof(myfs_context));
        contexto->backing_file_fd = -1;
        return -1;
    }


    if (contexto->sb->inode_table % _Alignof(inode) != 0 ||
        contexto->sb->datablock_table % _Alignof(dentry) != 0){

        munmap(memoria,tam_imagen);
        close(contexto->backing_file_fd);
        memset(contexto,0,sizeof(myfs_context));
        contexto->backing_file_fd = -1;
        return -1;
    }

  
    contexto->inode_bitmap =
        base + contexto->sb->inode_bitmap_start;

    contexto->datablock_bitmap =
        base + contexto->sb->datablock_bitmap_start;


    contexto->inode_table =
        (inode *)(base + contexto->sb->inode_table);

    contexto->datablock_table =
        base + contexto->sb->datablock_table;

  
    contexto->dentries_per_datablock =
        contexto->sb->datablock_size / sizeof(dentry);


    uint32_t indice_inodo = contexto->sb->free_inode_idx;
    uint32_t indice_bloque = contexto->sb->free_datablock_idx;


    if ((contexto->sb->free_inode_count == 0 &&
         indice_inodo != 0) ||

        (contexto->sb->free_inode_count > 0 &&
         (indice_inodo <= 1 ||
          indice_inodo > contexto->sb->inode_count ||
          (contexto->inode_bitmap[indice_inodo / 8] &
           (1 << (7 - indice_inodo % 8)))))){

        munmap(memoria,tam_imagen);
        close(contexto->backing_file_fd);
        memset(contexto,0,sizeof(myfs_context));
        contexto->backing_file_fd = -1;
        return -1;
    }


    if ((contexto->sb->free_datablock_count == 0 &&
         indice_bloque != 0) ||

        (contexto->sb->free_datablock_count > 0 &&
         (indice_bloque <= 1 ||
          indice_bloque > contexto->sb->datablock_count ||
          (contexto->datablock_bitmap[indice_bloque / 8] &
           (1 << (7 - indice_bloque % 8)))))){

        munmap(memoria,tam_imagen);
        close(contexto->backing_file_fd);
        memset(contexto,0,sizeof(myfs_context));
        contexto->backing_file_fd = -1;
        return -1;
    }

 
    if ((contexto->inode_bitmap[0] & 0xC0) != 0xC0 ||
        (contexto->datablock_bitmap[0] & 0xC0) != 0xC0){

        munmap(memoria,tam_imagen);
        close(contexto->backing_file_fd);
        memset(contexto,0,sizeof(myfs_context));
        contexto->backing_file_fd = -1;
        return -1;
    }


    inode *raiz = &contexto->inode_table[1];


    if (!S_ISDIR(raiz->inode_mode) ||
        raiz->inode_link_count < 2 ||
        raiz->allocated_blocks == 0 ||
        raiz->allocated_blocks > DIRECT_POINTERS ||
        raiz->direct_pointer[0] != 1){

        munmap(memoria,tam_imagen);
        close(contexto->backing_file_fd);
        memset(contexto,0,sizeof(myfs_context));
        contexto->backing_file_fd = -1;
        return -1;
    }

    for (uint32_t i = 0; i < raiz->allocated_blocks; i++){

        uint32_t indice = raiz->direct_pointer[i];

        if (indice == 0 ||
            indice > contexto->sb->datablock_count ||
            !(contexto->datablock_bitmap[indice / 8] &
              (1 << (7 - indice % 8)))){

            munmap(memoria,tam_imagen);
            close(contexto->backing_file_fd);
            memset(contexto,0,sizeof(myfs_context));
            contexto->backing_file_fd = -1;
            return -1;
        }

        for (uint32_t j = 0; j < i; j++){

            if (raiz->direct_pointer[j] == indice){

                munmap(memoria,tam_imagen);
                close(contexto->backing_file_fd);
                memset(contexto,0,sizeof(myfs_context));
                contexto->backing_file_fd = -1;
                return -1;
            }
        }
    }

    uint8_t *bloque_raiz =
        contexto->datablock_table +
        (size_t)raiz->direct_pointer[0] *
        contexto->sb->datablock_size;

    dentry *dentries = (dentry *)bloque_raiz;

    if (dentries[0].inode_idx != 1 ||
        strncmp(dentries[0].name,".",MAX_DENTRY_NAME_LENGTH) != 0 ||
        dentries[1].inode_idx != 1 ||
        strncmp(dentries[1].name,"..",MAX_DENTRY_NAME_LENGTH) != 0){

        munmap(memoria,tam_imagen);
        close(contexto->backing_file_fd);
        memset(contexto,0,sizeof(myfs_context));
        contexto->backing_file_fd = -1;
        return -1;
    }

    return 0;
}

int anadir_dentry(myfs_context *context, const char *path, uint32_t inode_idx){


    if (path == NULL || path[0] != '/') return -ENOENT;
    if (strlen(path) >= PATH_MAX) return -ENAMETOOLONG;


    char nombre[MAX_DENTRY_NAME_LENGTH];

    if (nombre_de_fichero(nombre,sizeof(nombre),path) != 0)
        return -ENAMETOOLONG;

    if (nombre[0] == '\0') return -EEXIST;
    if (strcmp(nombre,".") == 0 || strcmp(nombre,"..") == 0)
        return -EEXIST;

   
    char ruta_padre[PATH_MAX];

    strcpy(ruta_padre,path);
    eliminar_nombre_fichero(ruta_padre);

   
    inode *padre = NULL;

    if (obtener_inodo_path(context,ruta_padre,&padre) == 0)
        return -ENOENT;

    if (!S_ISDIR(padre->inode_mode)) return -ENOTDIR;


    if (inode_idx == 0 || inode_idx > context->sb->inode_count)
        return -ENOENT;


    int total_dentries = padre->allocated_blocks *
                         context->dentries_per_datablock;

    for (int i = 0; i < total_dentries; i++){

        dentry *dent = NULL;

        obtener_dentry(context,padre,i,&dent);

        if (dent == NULL) return -ENOENT;

        if (dent->inode_idx == 0) continue;

        if (strcmp(dent->name,nombre) == 0) return -EEXIST;
    }


    dentry *dent = NULL;

    obtener_dentry_libre(context,padre,&dent);

    if (dent == NULL) return -ENOSPC;


    strcpy(dent->name,nombre);
    dent->inode_idx = inode_idx;

    return 0;
}

int eliminar_dentry(myfs_context *context, const char *path){


    if (path == NULL || path[0] != '/') return -ENOENT;
    if (strlen(path) >= PATH_MAX) return -ENOENT;

  
    char nombre[MAX_DENTRY_NAME_LENGTH];

    if (nombre_de_fichero(nombre,sizeof(nombre),path) != 0)
        return -ENOENT;

    if (nombre[0] == '\0') return -ENOENT;
    if (strcmp(nombre,".") == 0 || strcmp(nombre,"..") == 0)
        return -ENOENT;


    char ruta_padre[PATH_MAX];

    strcpy(ruta_padre,path);
    eliminar_nombre_fichero(ruta_padre);


    inode *padre = NULL;

    if (obtener_inodo_path(context,ruta_padre,&padre) == 0)
        return -ENOENT;

    if (!S_ISDIR(padre->inode_mode)) return -ENOENT;


    int total_dentries = padre->allocated_blocks *
                         context->dentries_per_datablock;

    for (int i = 0; i < total_dentries; i++){

        dentry *dent = NULL;

        obtener_dentry(context,padre,i,&dent);

        if (dent == NULL) return -ENOENT;

        if (dent->inode_idx == 0) continue;

        if (strcmp(dent->name,nombre) == 0){

      
            dent->inode_idx = 0;

            return 0;
        }
    }


    return -ENOENT;
}

void liberar_inode(myfs_context *context, uint32_t inode_idx){

    if (inode_idx <= 1 || inode_idx > context->sb->inode_count)
        return;

    
    inode *inodo = NULL;

    obtener_inodo(context,inode_idx,&inodo);

    if (inodo == NULL) return;

    if (inodo->allocated_blocks > DIRECT_POINTERS) return;

    for (uint32_t i = 0; i < inodo->allocated_blocks; i++){

        marcar_datablock_libre(context,inodo->direct_pointer[i]);
    }

    memset(inodo,0,sizeof(inode));

    marcar_inodo_libre(context,inode_idx);

    return;
}

int truncate_file(myfs_context *context, inode *inod, off_t size){

    uint32_t tam_bloque = context->sb->datablock_size;
    uint32_t tam_maximo = DIRECT_POINTERS * tam_bloque;

    if (size > tam_maximo) return -EFBIG;

    if (size == inod->file_size) return 0;

    uint32_t bloques_necesarios = size / tam_bloque +
                                 (size % tam_bloque != 0);

    if (size < inod->file_size){

        while (inod->allocated_blocks > bloques_necesarios){

            uint32_t posicion = inod->allocated_blocks - 1;

            marcar_datablock_libre(context,inod->direct_pointer[posicion]);

            inod->direct_pointer[posicion] = 0;
            inod->allocated_blocks--;
        }

        if (size % tam_bloque != 0){

            uint8_t *datablock = NULL;

            obtener_datablock(context,
                              inod->direct_pointer[bloques_necesarios - 1],
                              &datablock);

            uint32_t desplazamiento = size % tam_bloque;

            memset(datablock + desplazamiento,0,
                   tam_bloque - desplazamiento);
        }

    } else {

        if (bloques_necesarios > inod->allocated_blocks){

            uint32_t bloques_adicionales =
                bloques_necesarios - inod->allocated_blocks;

            if (bloques_adicionales > context->sb->free_datablock_count)
                return -ENOSPC;
        }

        uint32_t bloques_originales = inod->allocated_blocks;

        while (inod->allocated_blocks < bloques_necesarios){

            uint8_t *datablock = NULL;

            obtener_datablock_libre(context,inod,&datablock);

            if (datablock == NULL){

                while (inod->allocated_blocks > bloques_originales){

                    uint32_t posicion = inod->allocated_blocks - 1;

                    marcar_datablock_libre(context,
                                          inod->direct_pointer[posicion]);

                    inod->direct_pointer[posicion] = 0;
                    inod->allocated_blocks--;
                }

                return -ENOSPC;
            }

            memset(datablock,0,tam_bloque);
        }

        uint32_t offset = inod->file_size;

        while (offset < size){

            uint32_t bloque = offset / tam_bloque;
            uint32_t desplazamiento = offset % tam_bloque;

            uint8_t *datablock = NULL;

            obtener_datablock(context,inod->direct_pointer[bloque],
                              &datablock);

            uint32_t bytes = tam_bloque - desplazamiento;

            if (bytes > size - offset){
                bytes = size - offset;
            }

            memset(datablock + desplazamiento,0,bytes);

            offset += bytes;
        }
    }

    inod->file_size = size;

    return 0;
}