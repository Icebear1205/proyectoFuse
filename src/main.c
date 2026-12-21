#include "../include/utils/operaciones_fs.h"
#include "../include/utils/disk_access.h"

#include <stdio.h>
#include <stdlib.h>

static struct fuse_operations operaciones = {

    .getattr = myfs_getattr,
    .readdir = myfs_readdir,
    .open = myfs_open,
    .read = myfs_read,
    .write = myfs_write,
    .create = myfs_create,
    .unlink = myfs_rm,
    .mkdir = myfs_mkdir,
    .rmdir = myfs_rmdir,
    .rename = myfs_rename,
    .truncate = myfs_truncate

};

int main(int argc, char *argv[]){

    if (argc < 3){
        fprintf(stderr,
                "Uso: %s <imagen> <punto_montaje> [opciones FUSE]\n",
                argv[0]);

        return EXIT_FAILURE;
    }

    const char *backing_file = argv[1];

    myfs_context contexto;

    if (myfs_context_init(&contexto,backing_file) != 0){

        fprintf(stderr,"Error al inicializar la imagen de disco\n");

        return EXIT_FAILURE;
    }

    argv[1] = argv[0];
    argv++;
    argc--;

    return fuse_main(argc,argv,&operaciones,&contexto);
}