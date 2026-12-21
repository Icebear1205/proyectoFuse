#include "../include/myfs_ops.h"
#include "../include/disk_access.h"
#include "../include/utils/path_utils.h"
#include "../include/utils/dentry_utils.h"

#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <sys/stat.h>

#define ROOT_INODE_IDX 1

//=====================funciones obligatorias=======================
int myfs_getattr(const char *path, struct stat *st){
    //Sacamos el contexto 
    myfs_context *contexto = fuse_get_context()->private_data;
    inode *inodo;

    //Si no existe un inodoo de la ruta, devolvemos error
    uint32_t idx = obtener_inodo_path(contexto, path, &inodo);
    if(idx == 0) return -ENOENT;

    //Copiamos los datos del inodoo al stat
    memset(st, 0, sizeof(*st));
    st->st_ino     = idx;
    st->st_mode    = inodo->inode_mode;
    st->st_nlink   = inodo->inode_link_count;
    st->st_uid     = inodo->inode_uid;
    st->st_gid     = inodo->inode_gid;
    st->st_size    = inodo->file_size;
    st->st_blksize = contexto->sb->datablock_size;
    st->st_blocks  = (blkcnt_t) inodo->allocated_blocks * contexto->sb->datablock_size / 512;
    st->st_atim    = inodo->inode_atime;
    st->st_mtim    = inodo->inode_mtime;
    st->st_ctim    = inodo->inode_ctime;
    return 0;
}

int myfs_readdir(const char *path, void *buf, fuse_fill_dir_t filler, off_t offset, struct fuse_file_info *fi){
    //No se usan, paara que el compilador no avise
    (void) offset; (void) fi;

    myfs_context *contexto = fuse_get_context()->private_data;
    inode *dir;
    if (obtener_inodo_path(contexto, path, &dir) == 0) return -ENOENT; //Comprobamos que la ruta existe
    if (!S_ISDIR(dir->inode_mode)) return -ENOTDIR; //Comprobamos, si existe, que es un directorio y no un fichero

    //Añade . el directorio y .. el padre
    filler(buf, ".", NULL, 0);
    filler(buf, "..", NULL, 0);

    //Recorremos los dentrys uno a uno 
    dentry *d;
    for (int i = 0; ; i++) {
        obtener_dentry(contexto, dir, i, &d);
        if (d == NULL) break;                    // fin de los bloques del directorio
        if (d->inode_idx == 0) continue;         // dentry libre
        if (strcmp(d->name, ".") == 0 || strcmp(d->name, "..") == 0) continue;  // ya añadidas
        if (filler(buf, d->name, NULL, 0) != 0) break;  // buffer de FUSE lleno
    }
    clock_gettime(CLOCK_REALTIME, &dir->inode_atime); //Actualizamos el tiempo de acceso 
    return 0;
}

int myfs_open(const char *path, struct fuse_file_info *fi){ //El fichero se puede abrir si existe y no es un directorio
    (void) fi;

    myfs_context *contexto = fuse_get_context()->private_data;
    inode *inodo;

    if (obtener_inodo_path(contexto, path, &inodo) == 0) return -ENOENT; 
    if (S_ISDIR(inodo->inode_mode)) return -EISDIR;

    return 0;
}

int myfs_read(const char *path, char *buf, size_t size, off_t offset, struct fuse_file_info *fi){

    (void) fi;

    myfs_context *contexto = fuse_get_context()->private_data;
    inode *inodo;

    if (obtener_inodo_path(contexto,path,&inodo) == 0) return -ENOENT;
    if (S_ISDIR(inodo->inode_mode)) return -EISDIR;
    if (offset < 0) return -EINVAL;
    if (size == 0) return 0;

    // Comprobamos si hemos llegado al final del fichero
    if ((uint64_t)offset >= inodo->file_size) return 0;

    // Recortamos la lectura al tamano del fichero
    if (size > inodo->file_size - (uint64_t)offset){
        size = inodo->file_size - (uint64_t)offset;
    }

    // Leemos los datos del fichero
    uint32_t bytes_leidos =
        leer_fichero(contexto,inodo,size,offset,buf);

    // Comprobamos que se han leido todos los bytes
    if (bytes_leidos != size) return -EIO;

    // Actualizamos el tiempo de acceso
    clock_gettime(CLOCK_REALTIME,&inodo->inode_atime);

    return (int)bytes_leidos;
}

int myfs_write(const char *path, const char *buf, size_t size, off_t offset, struct fuse_file_info *fi){

    (void) fi;

    myfs_context *contexto = fuse_get_context()->private_data;
    inode *inodo;

    if (obtener_inodo_path(contexto,path,&inodo) == 0) return -ENOENT;
    if (S_ISDIR(inodo->inode_mode)) return -EISDIR;
    if (offset < 0) return -EINVAL;
    if (size == 0) return 0;

    // Calculamos el tamano maximo de un fichero
    uint64_t max =
        (uint64_t)DIRECT_POINTERS * contexto->sb->datablock_size;

    // Comprobamos que la escritura no supera el tamano maximo
    if ((uint64_t)offset >= max ||
        size > max - (uint64_t)offset){

        return -EFBIG;
    }

    // Calculamos los bloques necesarios para la escritura
    uint64_t fin = (uint64_t)offset + size;

    uint32_t bloques_necesarios =
        (fin + contexto->sb->datablock_size - 1) /
        contexto->sb->datablock_size;

    // Comprobamos si hay suficientes bloques libres
    if (bloques_necesarios > inodo->allocated_blocks){

        uint32_t bloques_adicionales =
            bloques_necesarios - inodo->allocated_blocks;

        if (bloques_adicionales > contexto->sb->free_datablock_count){
            return -ENOSPC;
        }
    }

    // Escribimos los datos en el fichero
    uint32_t bytes_escritos =
        escribir_fichero(contexto,inodo,size,offset,buf);

    // Actualizamos los tiempos si se han escrito datos
    if (bytes_escritos > 0){
        clock_gettime(CLOCK_REALTIME,&inodo->inode_mtime);
        inodo->inode_ctime = inodo->inode_mtime;
    }

    // Comprobamos que la escritura se ha completado
    if (bytes_escritos != size) return -EIO;

    return (int)bytes_escritos;
}

int myfs_create(const char *path, mode_t mode, struct fuse_file_info *fi){
    (void) fi;

    //Guardamos todo el contexto y no solo private data
    struct fuse_context *contextoFuse = fuse_get_context(); 
    myfs_context *contexto = contextoFuse->private_data;
    inode *inodo, *padre;

    if (obtener_inodo_path(contexto, path, &inodo) != 0) return -EEXIST; //Si ya existe, error

    //El nombre del fichero debe de caber en una dentry
    char nombre[MAX_DENTRY_NAME_LENGTH];
    if (nombre_de_fichero(nombre, sizeof(nombre), path) != 0) return -ENAMETOOLONG;

    // El padre debe existir y ser un directorio
    char ruta_padre[PATH_MAX];  // FUSE nunca pasa rutas de mas de PATH_MAX
    strncpy(ruta_padre, path, PATH_MAX - 1);
    ruta_padre[PATH_MAX - 1] = '\0';
    eliminar_nombre_fichero(ruta_padre);

    if (obtener_inodo_path(contexto, ruta_padre, &padre) == 0) return -ENOENT;
    if (!S_ISDIR(padre->inode_mode)) return -ENOTDIR;

    uint32_t idx = crear_fichero(contexto, path, (mode & 07777) | S_IFREG, contextoFuse->uid, contextoFuse->gid, &inodo);
    if (idx == 0) return -ENOSPC;

    clock_gettime(CLOCK_REALTIME, &padre->inode_mtime);
    padre->inode_ctime = padre->inode_mtime;
    return 0;
}

int myfs_rm(const char *path){
    myfs_context *contexto = fuse_get_context()->private_data;
    inode *inodo, *padre;
    int r;

    uint32_t idx = obtener_inodo_path(contexto, path, &inodo);
    if (idx == 0) return -ENOENT;
    if (S_ISDIR(inodo->inode_mode)) return -EISDIR;

    char ruta_padre[PATH_MAX];
    strncpy(ruta_padre, path, PATH_MAX - 1);
    ruta_padre[PATH_MAX - 1] = '\0';
    eliminar_nombre_fichero(ruta_padre);
    if (obtener_inodo_path(contexto, ruta_padre, &padre) == 0) return -ENOENT;

    //Quitamos el nombre del fichero del directorio en el que esta 
    if ((r = eliminar_dentry(contexto, path)) != 0) return r;

    //Restamos un enlace
    inodo->inode_link_count--;
    clock_gettime(CLOCK_REALTIME, &inodo->inode_ctime);

    //Si no hay enlaces a inodos, liberamos
    if (inodo->inode_link_count == 0)
        liberar_inode(contexto, idx);

    clock_gettime(CLOCK_REALTIME, &padre->inode_mtime);
    padre->inode_ctime = padre->inode_mtime;
    return 0;
}

int myfs_mkdir(const char *path, mode_t mode){
    struct fuse_context *contextoFuse = fuse_get_context();
    myfs_context *contexto = contextoFuse->private_data;
    inode *inodo, *padre;

    if (obtener_inodo_path(contexto, path, &inodo) != 0) return -EEXIST;

    char nombre[MAX_DENTRY_NAME_LENGTH];
    if (nombre_de_fichero(nombre, sizeof(nombre), path) != 0) return -ENAMETOOLONG;

    char ruta_padre[PATH_MAX];
    strncpy(ruta_padre, path, PATH_MAX - 1);
    ruta_padre[PATH_MAX - 1] = '\0';
    eliminar_nombre_fichero(ruta_padre);
    if (obtener_inodo_path(contexto, ruta_padre, &padre) == 0) return -ENOENT;
    if (!S_ISDIR(padre->inode_mode)) return -ENOTDIR;
    if (padre->inode_link_count == UINT16_MAX) return -EMLINK; //Comprobamos que el contador de enlaces del padre no esté al máximo, porque al crear el directorio se le suma 1

    //Cremamos el nuevo directorio
    crear_directorio(contexto, path, (mode & 07777) | S_IFDIR, contextoFuse->uid, contextoFuse->gid, &inodo);
    if (inodo == NULL) return -ENOSPC; //Comprobamos que hemos creado el directorio con exito

    padre->inode_link_count++;  //El padre gana un enlace
    clock_gettime(CLOCK_REALTIME, &padre->inode_mtime);
    padre->inode_ctime = padre->inode_mtime;
    return 0;
}

int myfs_rmdir(const char *path){
    myfs_context *contexto = fuse_get_context()->private_data;
    inode *directorio, *padre;
    dentry *d;
    int r;

    uint32_t idx = obtener_inodo_path(contexto, path, &directorio);
    if (idx == 0) return -ENOENT;
    if (!S_ISDIR(directorio->inode_mode)) return -ENOTDIR;
    if (idx == ROOT_INODE_IDX) return -EBUSY; //Que no sea la raiz, esta no se puede borrar

    //Comprobamos que este vacío el directorio, si no está vacío no se puede eliminar ya que los inodos de los archivos dentro del directorio quedarían marcados como ocupados y ya la raiz no tendria manerda de acceder a ellos
    for (int i = 0; ; i++) {
        obtener_dentry(contexto, directorio, i, &d);
        if (d == NULL) break;
        if (d->inode_idx != 0 && strcmp(d->name, ".") != 0 && strcmp(d->name, "..") != 0)
            return -ENOTEMPTY;
    }

    char ruta_padre[PATH_MAX];
    strncpy(ruta_padre, path, PATH_MAX - 1);
    ruta_padre[PATH_MAX - 1] = '\0';
    eliminar_nombre_fichero(ruta_padre);
    if (obtener_inodo_path(contexto, ruta_padre, &padre) == 0) return -ENOENT;

    if ((r = eliminar_dentry(contexto, path)) != 0) return r;
    liberar_inode(contexto, idx);

    //Restamos el enlace al padre
    padre->inode_link_count--;
    clock_gettime(CLOCK_REALTIME, &padre->inode_mtime);
    padre->inode_ctime = padre->inode_mtime;
    return 0;
}

int myfs_rename(const char *oldpath , const char *newpath){
    myfs_context *contexto = fuse_get_context()->private_data;
    inode *inodo, *destino, *padre_viejo, *padre_nuevo;
    dentry *d;
    int r;

    // Validamos que lo que queremos mover realmente existe
    uint32_t idx = obtener_inodo_path(contexto, oldpath, &inodo);
    if (idx == 0) return -ENOENT;
    if (idx == ROOT_INODE_IDX) return -EBUSY; //Tampoco puede ser la raiz
    if (strcmp(oldpath, newpath) == 0) return 0; //Si origen y destino son la misma ruta no hay nada que hacer

    // El nombre nuevo debe caber
    char nombre[MAX_DENTRY_NAME_LENGTH];
    if (nombre_de_fichero(nombre, sizeof(nombre), newpath) != 0) return -ENAMETOOLONG;

    //Obtenemos los 2 padres
    char ruta_padre[PATH_MAX];
    strncpy(ruta_padre, oldpath, PATH_MAX - 1);
    ruta_padre[PATH_MAX - 1] = '\0';
    eliminar_nombre_fichero(ruta_padre);
    uint32_t idx_pv = obtener_inodo_path(contexto, ruta_padre, &padre_viejo);
    if (idx_pv == 0) return -ENOENT;

    strncpy(ruta_padre, newpath, PATH_MAX - 1);
    ruta_padre[PATH_MAX - 1] = '\0';
    eliminar_nombre_fichero(ruta_padre);
    uint32_t idx_pn = obtener_inodo_path(contexto, ruta_padre, &padre_nuevo);
    if (idx_pn == 0) return -ENOENT;
    if (!S_ISDIR(padre_nuevo->inode_mode)) return -ENOTDIR;

    int es_dir = S_ISDIR(inodo->inode_mode);

    // Comprobaciones de directorios
    if (es_dir) {
        size_t n = strlen(oldpath);
        if (strncmp(newpath, oldpath, n) == 0 && newpath[n] == '/') return -EINVAL;
        if (idx_pv != idx_pn && padre_nuevo->inode_link_count == UINT16_MAX) return -EMLINK;
    }

    // Si el destino ya existe (fichero o directorio), lo borramos para sustituirlo
    uint32_t idx_dest = obtener_inodo_path(contexto, newpath, &destino);
    if (idx_dest != 0) {
        if (idx_dest == idx) return 0;

        if (S_ISDIR(destino->inode_mode)) {
            if (!es_dir) return -EISDIR;
            for (int i = 0; ; i++) {
                obtener_dentry(contexto, destino, i, &d);
                if (d == NULL) break;
                if (d->inode_idx != 0 && strcmp(d->name, ".") != 0 && strcmp(d->name, "..") != 0)
                    return -ENOTEMPTY;
            }
            if ((r = eliminar_dentry(contexto, newpath)) != 0) return r;
            liberar_inode(contexto, idx_dest);
            padre_nuevo->inode_link_count--;
        } else {
            if (es_dir) return -ENOTDIR;
            if ((r = eliminar_dentry(contexto, newpath)) != 0) return r;
            destino->inode_link_count--;
            if (destino->inode_link_count == 0)
                liberar_inode(contexto, idx_dest);
        }
    }

    // Movemos la dentry
    if ((r = anadir_dentry(contexto, newpath, idx)) != 0) return r;
    if ((r = eliminar_dentry(contexto, oldpath)) != 0) return r;

    // Si un directorio cambia de padre
    if (es_dir && idx_pv != idx_pn) {
        for (int i = 0; ; i++) {
            obtener_dentry(contexto, inodo, i, &d);
            if (d == NULL) break;
            if (d->inode_idx != 0 && strcmp(d->name, "..") == 0) {
                d->inode_idx = idx_pn;
                break;
            }
        }
        padre_viejo->inode_link_count--; //Actualizamos los link_count
        padre_nuevo->inode_link_count++;
    }

    // Actualizamos los tiempos
    struct timespec t;
    clock_gettime(CLOCK_REALTIME, &t);
    inodo->inode_ctime = t;
    padre_viejo->inode_mtime = padre_viejo->inode_ctime = t;
    padre_nuevo->inode_mtime = padre_nuevo->inode_ctime = t;
    return 0;
}

int myfs_truncate(const char *path, off_t offset){

    myfs_context *contexto = fuse_get_context()->private_data;
    inode *inodo;

    // Comprobamos que el fichero existe
    if (obtener_inodo_path(contexto,path,&inodo) == 0){
        return -ENOENT;
    }

    // Comprobamos que no es un directorio
    if (S_ISDIR(inodo->inode_mode)) return -EISDIR;

    // Comprobamos que el nuevo tamano es valido
    if (offset < 0) return -EINVAL;

    // Modificamos el tamano del fichero
    int resultado = truncate_file(contexto,inodo,offset);

    if (resultado != 0) return resultado;

    // Actualizamos los tiempos
    clock_gettime(CLOCK_REALTIME,&inodo->inode_mtime);
    inodo->inode_ctime = inodo->inode_mtime;

    return 0;
}

//opcional
int myfs_chmod(const char *path, mode_t mode);
int myfs_chown(const char *path, uid_t uid, gid_t gid);
int myfs_utimens(const char *path, const struct timespec tv[2]);
int myfs_symlink(const char *target, const char *linkpath);
int myfs_hardlink(const char *oldpath, const char *newpath);