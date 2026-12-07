/*
 * lectura.h
 *
 * Lectura del CSV del dataset (Parte 1) sin librerias externas.
 *   - Separador autodetectado entre ',', ';' y tabulador.
 *   - Decimal con punto o con coma.
 *   - Las columnas se localizan por el nombre de la cabecera, asi que el orden
 *     no importa. Obligatorias: local, nivel_rival, pos_osasuna, pos_rival,
 *     pts_ult5, gf_ult5, gc_ult5, descanso, resultado. Opcionales (solo
 *     identificacion): temporada, jornada, rival.
 *   - Valores ausentes o erroneos (vacio, NA, ?, texto en una columna numerica,
 *     clase distinta de G/E/P...): el ejemplo se DESCARTA y se cuenta. Se
 *     descarta (en vez de rellenar con la media) porque el dataset se genera
 *     con un programa propio y no deberia haberlos: si aparecen, hay un error
 *     que conviene ver, no tapar.
 */
#ifndef LECTURA_H
#define LECTURA_H

#include "ejemplo.h"

typedef struct {
    int leidas;
    int descartadas;
    int columnas;
    char separador;
} InformeLectura;

/*
 * Carga el CSV en la lista (que debe estar iniciada). Devuelve el numero de
 * ejemplos cargados, -1 si no se puede abrir, -2 si faltan columnas
 * obligatorias, -3 si falla la memoria.
 */
int cargar_csv(const char *ruta, Lista *lista, InformeLectura *inf);

#endif
