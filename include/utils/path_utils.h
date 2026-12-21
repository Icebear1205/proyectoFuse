#ifndef _PATH_UTILS_H_
#define _PATH_UTILS_H_

// Guarda en destino el dentry actual del path de entrada, sin sobrepasar la memoria reservada de destino; Devuelve 0 si no hay fallos y -1 si los hay
int dentry_actual(char *destino, int memoria_destino,const char *entrada);

// Guarda el nombre del fichero
int nombre_de_fichero(char *destino, int memoria_destino,const char *entrada);

// Devuelve el path de entrada sin el ultimo argumento
void eliminar_nombre_fichero(char *entrada);

// Salta las barras en el path
void saltar_barras(const char **entrada);

#endif