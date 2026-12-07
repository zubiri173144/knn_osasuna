#include <stdlib.h>
#include "enn.h"

int enn(Lista *train, int k, const Config *cfg, int eliminados_por_clase[NUM_CLASES])
{
    Ejemplo *e;
    Vecino *vec;
    int pred, c;

    for (c = 0; c < NUM_CLASES; c++) {
        eliminados_por_clase[c] = 0;
    }
    if (k < 1 || train->n <= k) {
        return -1;
    }
    vec = (Vecino *)malloc((size_t)k * sizeof(Vecino));
    if (vec == NULL) {
        return -1;
    }
    /* Fase 1: marcar */
    for (e = train->cabeza; e != NULL; e = e->sig) {
        e->marca = 0;
    }
    for (e = train->cabeza; e != NULL; e = e->sig) {
        pred = clasificar(e, train, k, cfg, vec);
        if (pred != e->clase) {
            e->marca = 1;
        }
    }
    free(vec);
    /* Fase 2: eliminar */
    return lista_eliminar_marcados(train, eliminados_por_clase);
}

int enn_repetido(Lista *train, int k, const Config *cfg, int max_iter, int *iteraciones,
                 int eliminados_por_clase[NUM_CLASES])
{
    int parcial[NUM_CLASES], total = 0, quitados, c;

    for (c = 0; c < NUM_CLASES; c++) {
        eliminados_por_clase[c] = 0;
    }
    *iteraciones = 0;
    while (*iteraciones < max_iter) {
        quitados = enn(train, k, cfg, parcial);
        if (quitados <= 0) {
            break;
        }
        (*iteraciones)++;
        total += quitados;
        for (c = 0; c < NUM_CLASES; c++) {
            eliminados_por_clase[c] += parcial[c];
        }
    }
    return total;
}
