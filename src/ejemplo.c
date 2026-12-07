#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ejemplo.h"

const char *nombre_num(int i)
{
    const char *nombres[NUM_NUM] = {"pos_osasuna", "pos_rival", "pts_ult5",
                                    "gf_ult5", "gc_ult5", "descanso"};
    return (i >= 0 && i < NUM_NUM) ? nombres[i] : "?";
}

const char *nombre_cat(int i)
{
    const char *nombres[NUM_CAT] = {"local", "nivel_rival"};
    return (i >= 0 && i < NUM_CAT) ? nombres[i] : "?";
}

char letra_clase(int c)
{
    const char letras[NUM_CLASES] = {'G', 'E', 'P'};
    return (c >= 0 && c < NUM_CLASES) ? letras[c] : '?';
}

int clase_de_letra(char letra)
{
    if (letra == 'G') return 0;
    if (letra == 'E') return 1;
    if (letra == 'P') return 2;
    return -1;
}

const char *nombre_nivel(int v)
{
    if (v == 0) return "grande";
    if (v == 1) return "medio";
    if (v == 2) return "peque";
    return "?";
}

int nivel_de_nombre(const char *s)
{
    if (strcmp(s, "grande") == 0) return 0;
    if (strcmp(s, "medio") == 0) return 1;
    if (strcmp(s, "peque") == 0) return 2;
    return -1;
}

Ejemplo *ejemplo_crear(void)
{
    Ejemplo *e = (Ejemplo *)calloc(1, sizeof(Ejemplo));
    return e;
}

Ejemplo *lista_insertar_copia(Lista *l, const Ejemplo *e)
{
    Ejemplo *nuevo = (Ejemplo *)malloc(sizeof(Ejemplo));
    if (nuevo == NULL) {
        return NULL;
    }
    *nuevo = *e;
    nuevo->marca = 0;
    lista_insertar(l, nuevo);
    return nuevo;
}

int lista_copiar(const Lista *origen, Lista *destino)
{
    const Ejemplo *p;
    for (p = origen->cabeza; p != NULL; p = p->sig) {
        if (lista_insertar_copia(destino, p) == NULL) {
            return 0;
        }
    }
    return 1;
}

int lista_indice(const Lista *l, const Ejemplo *e)
{
    const Ejemplo *p;
    int i = 0;
    for (p = l->cabeza; p != NULL; p = p->sig) {
        if (p == e) {
            return i;
        }
        i++;
    }
    return -1;
}

Ejemplo *lista_nodo(const Lista *l, int indice)
{
    Ejemplo *p = l->cabeza;
    int i = 0;
    if (indice < 0) {
        return NULL;
    }
    while (p != NULL && i < indice) {
        p = p->sig;
        i++;
    }
    return p;
}

/* Elimina (y libera) los nodos con marca != 0 en un solo recorrido. */
int lista_eliminar_marcados(Lista *l, int por_clase[NUM_CLASES])
{
    Ejemplo *prev = NULL, *p = l->cabeza, *sig;
    int eliminados = 0, c;
    if (por_clase != NULL) {
        for (c = 0; c < NUM_CLASES; c++) {
            por_clase[c] = 0;
        }
    }
    while (p != NULL) {
        sig = p->sig;
        if (p->marca) {
            if (prev == NULL) {
                l->cabeza = sig;
            } else {
                prev->sig = sig;
            }
            if (p == l->cola) {
                l->cola = prev;
            }
            if (por_clase != NULL) {
                por_clase[p->clase]++;
            }
            free(p);
            l->n--;
            eliminados++;
        } else {
            prev = p;
        }
        p = sig;
    }
    return eliminados;
}

void lista_iniciar(Lista *l)
{
    l->cabeza = NULL;
    l->cola = NULL;
    l->n = 0;
}

void lista_insertar(Lista *l, Ejemplo *e)
{
    e->sig = NULL;
    if (l->cola == NULL) {
        l->cabeza = e;
    } else {
        l->cola->sig = e;
    }
    l->cola = e;
    l->n++;
}

void lista_liberar(Lista *l)
{
    Ejemplo *p = l->cabeza, *sig;
    while (p != NULL) {
        sig = p->sig;
        free(p);
        p = sig;
    }
    lista_iniciar(l);
}

void lista_contar_clases(const Lista *l, int cuenta[NUM_CLASES])
{
    const Ejemplo *p;
    int c;
    for (c = 0; c < NUM_CLASES; c++) {
        cuenta[c] = 0;
    }
    for (p = l->cabeza; p != NULL; p = p->sig) {
        cuenta[p->clase]++;
    }
}

void ejemplo_imprimir(const Ejemplo *e, int normalizado)
{
    int i;
    printf("%s j%-2d %-14s local=%d nivel=%-6s", e->temporada, e->jornada, e->rival,
           e->cat[0], nombre_nivel(e->cat[1]));
    for (i = 0; i < NUM_NUM; i++) {
        printf(" %s=%.3f", nombre_num(i), normalizado ? e->norm[i] : e->num[i]);
    }
    printf(" CLASE=%c\n", letra_clase(e->clase));
}
