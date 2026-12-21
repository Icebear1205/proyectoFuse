#include "../include/estructuras_basicas/superblock.h"
#include "../include/estructuras_basicas/inode.h"
#include "../include/estructuras_basicas/dentry.h"

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <stddef.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <time.h>

#define TAM_BLOQUE 4096
#define MIB (1024ULL * 1024ULL)

static uint64_t alinear(uint64_t posicion, uint64_t alineacion){

    uint64_t resto = posicion % alineacion;

    if (resto == 0){
        return posicion;
    }

    return posicion + alineacion - resto;
}

int main(int argc, char *argv[]){

    // Comprobamos el numero de argumentos
    if (argc != 3){
        fprintf(stderr,"Uso: %s <imagen> <tamano_MiB>\n",argv[0]);
        return EXIT_FAILURE;
    }

    // Guardamos el nombre de la imagen
    const char *nombre_imagen = argv[1];

    // Convertimos el tamano a un numero entero
    char *fin;
    errno = 0;

    unsigned long long tam_mib = strtoull(argv[2],&fin,10);

    // Comprobamos que el tamano sea valido
    if (argv[2][0] < '0' || argv[2][0] > '9' ||
        errno != 0 || fin == argv[2] ||
        *fin != '\0' || tam_mib == 0 ||
        tam_mib > UINT32_MAX / MIB){

        fprintf(stderr,"Tamano de imagen no valido\n");
        return EXIT_FAILURE;
    }

    // Calculamos el tamano de la imagen en bytes
    uint64_t tam_imagen = tam_mib * MIB;
    // Calculamos el espacio ocupado por un inodo y sus bloques
    uint64_t tam_conjunto = sizeof(inode) +
        RATIO_DATABLOCKS_INODE * TAM_BLOQUE;

    // Estimamos el numero maximo de inodos
    uint32_t inode_count = tam_imagen / tam_conjunto;

    uint32_t datablock_count;

    uint64_t inode_bitmap_start;
    uint64_t datablock_bitmap_start;
    uint64_t inode_table_start;
    uint64_t datablock_table_start;

    uint64_t tam_bitmap_inodos;
    uint64_t tam_bitmap_datablocks;
    uint64_t tam_tabla_inodos;
    uint64_t tam_tabla_datablocks;

    uint64_t tam_necesario = 0;

    // Buscamos el mayor numero de inodos que cabe en la imagen
    while (inode_count > 0){

        // Calculamos el numero de bloques de datos
        datablock_count = inode_count * RATIO_DATABLOCKS_INODE;

        // Calculamos el tamano de cada region
        tam_bitmap_inodos = inode_count / 8 + 1;
        tam_bitmap_datablocks = datablock_count / 8 + 1;

        tam_tabla_inodos =
            ((uint64_t)inode_count + 1) * sizeof(inode);

        tam_tabla_datablocks =
            ((uint64_t)datablock_count + 1) * TAM_BLOQUE;

        // Calculamos los desplazamientos en bytes
        inode_bitmap_start = sizeof(superblock);

        datablock_bitmap_start =
            inode_bitmap_start + tam_bitmap_inodos;

        inode_table_start = alinear(
            datablock_bitmap_start + tam_bitmap_datablocks,
            _Alignof(inode)
        );

        datablock_table_start = alinear(
            inode_table_start + tam_tabla_inodos,
            _Alignof(dentry)
        );

        // Calculamos el espacio total necesario
        tam_necesario =
            datablock_table_start + tam_tabla_datablocks;

        // Comprobamos si cabe en la imagen
        if (tam_necesario <= tam_imagen){
            break;
        }

        // Reducimos el numero de inodos
        inode_count--;
    }

    // Comprobamos que exista espacio suficiente
    if (inode_count == 0){
        fprintf(stderr,"Imagen demasiado pequena\n");
        return EXIT_FAILURE;
    }


    printf("Numero de inodos: %u\n",inode_count);
    printf("Numero de bloques: %u\n",datablock_count);

    printf("Inicio bitmap inodos: %llu\n",
        (unsigned long long)inode_bitmap_start);

    printf("Inicio bitmap bloques: %llu\n",
        (unsigned long long)datablock_bitmap_start);

    printf("Inicio tabla inodos: %llu\n",
        (unsigned long long)inode_table_start);

    printf("Inicio tabla bloques: %llu\n",
        (unsigned long long)datablock_table_start);

    printf("Espacio necesario: %llu bytes\n",
        (unsigned long long)tam_necesario);

    printf("Espacio sobrante: %llu bytes\n",
        (unsigned long long)(tam_imagen - tam_necesario));

    printf("Imagen: %s\n",nombre_imagen);
    printf("Tamano: %llu MiB\n",tam_mib);
    printf("Bytes: %llu\n",(unsigned long long)tam_imagen);

    // Creamos el fichero imagen
    int fd = open(nombre_imagen,O_RDWR | O_CREAT | O_EXCL,0644);

    if (fd == -1){
        perror("Error al crear la imagen");
        return EXIT_FAILURE;
    }

    // Establecemos el tamano de la imagen
    if (ftruncate(fd,(off_t)tam_imagen) == -1){
        perror("Error al establecer el tamano de la imagen");
        close(fd);
        unlink(nombre_imagen);
        return EXIT_FAILURE;
    }

    // Mapeamos la imagen en memoria
    void *memoria = mmap(
        NULL,
        (size_t)tam_imagen,
        PROT_READ | PROT_WRITE,
        MAP_SHARED,
        fd,
        0
    );

    if (memoria == MAP_FAILED){
        perror("Error al mapear la imagen");
        close(fd);
        unlink(nombre_imagen);
        return EXIT_FAILURE;
    }

    // Obtenemos la direccion base de la imagen
    uint8_t *base = memoria;

    // Obtenemos el puntero al superbloque
    superblock *sb = (superblock *)base;

    // Inicializamos el superbloque
    memset(sb,0,sizeof(superblock));

    // Etiqueta del sistema de ficheros
    strcpy(sb->fs_label,"myfs");

    // Tamano de los bloques de datos
    sb->datablock_size = TAM_BLOQUE;

    // Numero total de inodos y bloques de datos
    sb->inode_count = inode_count;
    sb->datablock_count = datablock_count;

    // Numero de inodos y bloques de datos libres
    sb->free_inode_count = inode_count - 1;
    sb->free_datablock_count = datablock_count - 1;

    // Desplazamientos de los bitmaps
    sb->inode_bitmap_start = (uint32_t)inode_bitmap_start;
    sb->datablock_bitmap_start = (uint32_t)datablock_bitmap_start;

    // Indices de los primeros recursos libres
    sb->free_inode_idx = (inode_count > 1) ? 2 : 0;
    sb->free_datablock_idx = (datablock_count > 1) ? 2 : 0;

    // Desplazamientos de las tablas
    sb->inode_table = (uint32_t)inode_table_start;
    sb->datablock_table = (uint32_t)datablock_table_start;

    printf("Superbloque inicializado correctamente\n");

    // Obtenemos los punteros a los bitmaps
    uint8_t *inode_bitmap = base + sb->inode_bitmap_start;
    uint8_t *datablock_bitmap = base + sb->datablock_bitmap_start;
    
    // Inicializamos los bitmaps a cero
    memset(inode_bitmap,0,tam_bitmap_inodos);
    memset(datablock_bitmap,0,tam_bitmap_datablocks);

    // Marcamos los indices 0 y 1 como ocupados
    inode_bitmap[0] = (1 << 7) | (1 << 6);
    datablock_bitmap[0] = (1 << 7) | (1 << 6);

    printf("Bitmaps inicializados correctamente\n");

    // Obtenemos los punteros a las tablas
    inode *inode_table = (inode *)(base + sb->inode_table);
    uint8_t *datablock_table = base + sb->datablock_table;

    // Obtenemos el inodo raiz
    inode *raiz = &inode_table[1];

    // Inicializamos el inodo raiz
    memset(raiz,0,sizeof(inode));

    // Establecemos el tipo y los permisos
    raiz->inode_mode = S_IFDIR | 0755;

    // Establecemos el propietario y el grupo
    raiz->inode_uid = getuid();
    raiz->inode_gid = getgid();

    // Numero de enlaces
    raiz->inode_link_count = 2;

    // Tamano y bloques asignados
    raiz->file_size = 0;
    raiz->allocated_blocks = 1;

    // Asignamos el bloque de datos 1
    raiz->direct_pointer[0] = 1;

    // Inicializamos las marcas temporales
    if (clock_gettime(CLOCK_REALTIME,&raiz->inode_atime) == -1){
        perror("Error al obtener la fecha actual");
        munmap(memoria,(size_t)tam_imagen);
        close(fd);
        unlink(nombre_imagen);
        return EXIT_FAILURE;
    }

    raiz->inode_mtime = raiz->inode_atime;
    raiz->inode_ctime = raiz->inode_atime;

    printf("Inodo raiz inicializado correctamente\n");

    // Obtenemos el bloque de datos del directorio raiz
    uint8_t *bloque_raiz = datablock_table +
        raiz->direct_pointer[0] * sb->datablock_size;

    // Inicializamos el bloque de datos de la raiz
    memset(bloque_raiz,0,sb->datablock_size);

    // Interpretamos el bloque como un array de dentries
    dentry *dentries = (dentry *)bloque_raiz;

    // Creamos la entrada "."
    dentries[0].inode_idx = 1;
    strcpy(dentries[0].name,".");

    // Creamos la entrada ".."
    dentries[1].inode_idx = 1;
    strcpy(dentries[1].name,"..");

    printf("Dentries del directorio raiz inicializadas correctamente\n");


    // Sincronizamos los cambios con el fichero imagen
    if (msync(memoria,(size_t)tam_imagen,MS_SYNC) == -1){
        perror("Error al sincronizar la imagen");
        munmap(memoria,(size_t)tam_imagen);
        close(fd);
        unlink(nombre_imagen);
        return EXIT_FAILURE;
    }

    // Liberamos el mapeo
    if (munmap(memoria,(size_t)tam_imagen) == -1){
        perror("Error al liberar el mapeo");
        close(fd);
        unlink(nombre_imagen);
        return EXIT_FAILURE;
    }

    // Cerramos el fichero imagen
    if (close(fd) == -1){
        perror("Error al cerrar la imagen");
        unlink(nombre_imagen);
        return EXIT_FAILURE;
    }

    printf("Sistema de ficheros creado correctamente\n");

    return EXIT_SUCCESS;
}