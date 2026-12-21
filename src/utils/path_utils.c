#include "../../include/utils/path_utils.h"
#include <string.h>

void saltar_barras(const char** path){
    while(**path == '/'){
        (*path)++;
    }
}

int dentry_actual(char *destino, int memoria_destino,const char *entrada){
    int i = 0;

    if (memoria_destino<=0) return -1;

    saltar_barras(&entrada);

    while(entrada[i] != '/' && entrada[i] != '\0'){
        if (i>=memoria_destino-1){
            destino[0] = '\0';
            return -1;
        }
        destino[i] = entrada[i];
        i++;
    }

    destino[i] = '\0';
    return 0;
}

int nombre_de_fichero(char *destino, int memoria_destino,const char *entrada){
    const char *ultimo;

    if (memoria_destino <= 0) return -1;

    saltar_barras(&entrada);

    ultimo = entrada;

    while (*entrada != '\0') {
        if (*entrada == '/') {
            saltar_barras(&entrada);
            if (*entrada != '\0') {
                ultimo = entrada;
            }
        } else {
            entrada++;
        }
    }

    return dentry_actual(destino, memoria_destino, ultimo);
}

void eliminar_nombre_fichero(char *entrada){
    size_t i = strlen(entrada);

    // Saltamos si hay barras al final
    while (i > 0 && entrada[i - 1] == '/') {
        i--;
    }

    // Retrocedemos hasta encontrar una barra
    while (i > 0 && entrada[i - 1] != '/') {
        i--;
    }

    // Saltamos las barras que separan los componentes
    while (i > 1 && entrada[i - 1] == '/') {
        i--;
    }

    // Conservamos la raíz si la ruta es absoluta
    if (i == 0 && entrada[0] == '/') {
        i = 1;
    }

    entrada[i] = '\0';
}