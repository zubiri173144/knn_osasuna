#include <stdlib.h>
#include "particion.h"

uint32_t siguiente_aleatorio(uint32_t *estado)
{
    uint32_t x = *estado;
    if (x == 0) {
        x = 2463534242u;
    }
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *estado = x;
    return x;
}

/* Fisher-Yates sobre un vector de enteros. */
void barajar_indices(int *v, int m, uint32_t *estado)
{
    int i, j, aux;
    for (i = m - 1; i > 0; i--) {
        j = (int)(siguiente_aleatorio(estado) % (uint32_t)(i + 1));
        aux = v[i];
        v[i] = v[j];
        v[j] = aux;
    }
}

int dividir_estratificado(Lista *todos, Lista *train, Lista *test, double prop_train,
                          uint32_t semilla)
{
    int n = todos->n, c, i, j, m, ntrain;
    Ejemplo **orden;
    int *idx;
    char *a_train;
    Ejemplo *p;
    uint32_t estado = semilla;

    if (n < 2) {
        return 0;
    }
    orden = (Ejemplo **)malloc((size_t)n * sizeof(Ejemplo *));
    idx = (int *)malloc((size_t)n * sizeof(int));
    a_train = (char *)calloc((size_t)n, 1);
    if (orden == NULL || idx == NULL || a_train == NULL) {
        free(orden);
        free(idx);
        free(a_train);
        return 0;
    }
    i = 0;
    for (p = todos->cabeza; p != NULL; p = p->sig) {
        orden[i++] = p;
    }
    for (c = 0; c < NUM_CLASES; c++) {
        m = 0;
        for (i = 0; i < n; i++) {
            if (orden[i]->clase == c) {
                idx[m++] = i;
            }
        }
        if (m == 0) {
            continue;
        }
        barajar_indices(idx, m, &estado);
        ntrain = (int)(prop_train * m + 0.5);
        if (m >= 2 && ntrain >= m) ntrain = m - 1;   /* que haya al menos uno de cada clase en test */
        if (m >= 2 && ntrain < 1) ntrain = 1;
        if (m == 1) ntrain = 1;
        for (j = 0; j < m; j++) {
            a_train[idx[j]] = (char)(j < ntrain);
        }
    }
    /* Se reenlazan en el orden original (el reparto es aleatorio, el orden no). */
    todos->cabeza = NULL;
    todos->cola = NULL;
    todos->n = 0;
    for (i = 0; i < n; i++) {
        lista_insertar(a_train[i] ? train : test, orden[i]);
    }
    free(orden);
    free(idx);
    free(a_train);
    return 1;
}

int submuestra_aleatoria(const Lista *origen, Lista *destino, int m, uint32_t *estado)
{
    int n = origen->n, i, j, copiados = 0;
    const Ejemplo **orden, *aux;
    const Ejemplo *p;

    if (m > n) {
        m = n;
    }
    orden = (const Ejemplo **)malloc((size_t)n * sizeof(const Ejemplo *));
    if (orden == NULL) {
        return 0;
    }
    i = 0;
    for (p = origen->cabeza; p != NULL; p = p->sig) {
        orden[i++] = p;
    }
    for (i = 0; i < m; i++) {   /* Fisher-Yates parcial */
        j = i + (int)(siguiente_aleatorio(estado) % (uint32_t)(n - i));
        aux = orden[i];
        orden[i] = orden[j];
        orden[j] = aux;
        if (lista_insertar_copia(destino, orden[i]) == NULL) {
            break;
        }
        copiados++;
    }
    free(orden);
    return copiados;
}
