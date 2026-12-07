#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include "lectura.h"

#define MAX_LINEA 2048
#define MAX_CAMPOS 64
#define MAX_AVISOS 5

char detectar_separador(const char *linea)
{
    int comas = 0, puntos = 0, tabs = 0;
    const char *p;
    for (p = linea; *p != '\0'; p++) {
        if (*p == ',') comas++;
        else if (*p == ';') puntos++;
        else if (*p == '\t') tabs++;
    }
    if (puntos > comas && puntos >= tabs) return ';';
    if (tabs > comas && tabs > puntos) return '\t';
    return ',';
}

/* Quita saltos de linea finales y trocea por el separador (en el sitio). */
int dividir_campos(char *linea, char sep, char *campos[], int max)
{
    int n = 0;
    char *p = linea;
    size_t len = strlen(linea);
    while (len > 0 && (linea[len - 1] == '\n' || linea[len - 1] == '\r')) {
        linea[--len] = '\0';
    }
    campos[n++] = p;
    while (*p != '\0' && n < max) {
        if (*p == sep) {
            *p = '\0';
            campos[n++] = p + 1;
        }
        p++;
    }
    return n;
}

/* Quita espacios al principio y al final (en el sitio). */
char *recortar_espacios(char *s)
{
    size_t len;
    while (*s != '\0' && isspace((unsigned char)*s)) {
        s++;
    }
    len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) {
        s[--len] = '\0';
    }
    return s;
}

/* Lee un real (acepta coma decimal). Devuelve 1 si es valido y finito. */
int leer_real(const char *s, double *v)
{
    char buf[64];
    char *fin, *c;
    size_t len = strlen(s);
    if (len == 0 || len >= sizeof(buf)) {
        return 0;
    }
    strcpy(buf, s);
    for (c = buf; *c != '\0'; c++) {
        if (*c == ',') {
            *c = '.';
        }
    }
    *v = strtod(buf, &fin);
    if (fin == buf || *fin != '\0') {
        return 0;
    }
    return isfinite(*v) ? 1 : 0;
}

void copiar_texto(char *destino, const char *origen, size_t tam)
{
    strncpy(destino, origen, tam - 1);
    destino[tam - 1] = '\0';
}

int cargar_csv(const char *ruta, Lista *lista, InformeLectura *inf)
{
    char linea[MAX_LINEA];
    char *campos[MAX_CAMPOS];
    int col_num[NUM_NUM], col_cat[NUM_CAT];
    int col_clase = -1, col_temp = -1, col_jor = -1, col_riv = -1;
    int nc, k, j, maxidx = 0, faltan = 0, nlinea = 1, valido;
    char sep;
    FILE *f = fopen(ruta, "r");
    Ejemplo *e;

    inf->leidas = 0;
    inf->descartadas = 0;
    inf->columnas = 0;
    inf->separador = ',';
    if (f == NULL) {
        return -1;
    }
    if (fgets(linea, sizeof(linea), f) == NULL) {
        fclose(f);
        return -2;
    }
    if ((unsigned char)linea[0] == 0xEF && (unsigned char)linea[1] == 0xBB &&
        (unsigned char)linea[2] == 0xBF) {
        memmove(linea, linea + 3, strlen(linea + 3) + 1); /* quitar BOM */
    }
    sep = detectar_separador(linea);
    inf->separador = sep;
    nc = dividir_campos(linea, sep, campos, MAX_CAMPOS);
    inf->columnas = nc;

    for (j = 0; j < NUM_NUM; j++) col_num[j] = -1;
    for (j = 0; j < NUM_CAT; j++) col_cat[j] = -1;
    for (k = 0; k < nc; k++) {
        char *nombre = recortar_espacios(campos[k]);
        for (j = 0; j < NUM_NUM; j++) {
            if (strcmp(nombre, nombre_num(j)) == 0) col_num[j] = k;
        }
        for (j = 0; j < NUM_CAT; j++) {
            if (strcmp(nombre, nombre_cat(j)) == 0) col_cat[j] = k;
        }
        if (strcmp(nombre, "resultado") == 0) col_clase = k;
        else if (strcmp(nombre, "temporada") == 0) col_temp = k;
        else if (strcmp(nombre, "jornada") == 0) col_jor = k;
        else if (strcmp(nombre, "rival") == 0) col_riv = k;
    }
    for (j = 0; j < NUM_NUM; j++) {
        if (col_num[j] < 0) {
            fprintf(stderr, "Falta la columna '%s' en %s\n", nombre_num(j), ruta);
            faltan = 1;
        }
        if (col_num[j] > maxidx) maxidx = col_num[j];
    }
    for (j = 0; j < NUM_CAT; j++) {
        if (col_cat[j] < 0) {
            fprintf(stderr, "Falta la columna '%s' en %s\n", nombre_cat(j), ruta);
            faltan = 1;
        }
        if (col_cat[j] > maxidx) maxidx = col_cat[j];
    }
    if (col_clase < 0) {
        fprintf(stderr, "Falta la columna 'resultado' en %s\n", ruta);
        faltan = 1;
    }
    if (col_clase > maxidx) maxidx = col_clase;
    if (faltan) {
        fclose(f);
        return -2;
    }

    while (fgets(linea, sizeof(linea), f) != NULL) {
        nlinea++;
        nc = dividir_campos(linea, sep, campos, MAX_CAMPOS);
        if (nc == 1 && recortar_espacios(campos[0])[0] == '\0') {
            continue; /* linea vacia */
        }
        valido = (nc > maxidx);
        e = ejemplo_crear();
        if (e == NULL) {
            fclose(f);
            return -3;
        }
        for (j = 0; valido && j < NUM_NUM; j++) {
            valido = leer_real(recortar_espacios(campos[col_num[j]]), &e->num[j]);
        }
        if (valido) {
            char *s = recortar_espacios(campos[col_cat[0]]);
            if (strcmp(s, "1") == 0) e->cat[0] = 1;
            else if (strcmp(s, "0") == 0) e->cat[0] = 0;
            else valido = 0;
        }
        if (valido) {
            e->cat[1] = nivel_de_nombre(recortar_espacios(campos[col_cat[1]]));
            valido = (e->cat[1] >= 0);
        }
        if (valido) {
            char *s = recortar_espacios(campos[col_clase]);
            e->clase = (strlen(s) == 1) ? clase_de_letra(s[0]) : -1;
            valido = (e->clase >= 0);
        }
        if (!valido) {
            inf->descartadas++;
            if (inf->descartadas <= MAX_AVISOS) {
                fprintf(stderr, "Aviso: linea %d descartada (valor ausente o erroneo)\n", nlinea);
            }
            free(e);
            continue;
        }
        if (col_temp >= 0 && col_temp < nc) {
            copiar_texto(e->temporada, recortar_espacios(campos[col_temp]), MAX_TEMPORADA);
        }
        if (col_jor >= 0 && col_jor < nc) {
            e->jornada = atoi(recortar_espacios(campos[col_jor]));
        }
        if (col_riv >= 0 && col_riv < nc) {
            copiar_texto(e->rival, recortar_espacios(campos[col_riv]), MAX_NOMBRE);
        }
        lista_insertar(lista, e);
        inf->leidas++;
    }
    fclose(f);
    return inf->leidas;
}
