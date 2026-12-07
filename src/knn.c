#include <stddef.h>
#include <math.h>
#include "knn.h"

#define EPS 1e-9
#define GRANDE 1e300

double distancia(const Ejemplo *a, const Ejemplo *b, int usar_norm)
{
    double suma = 0.0, d;
    int i;
    for (i = 0; i < NUM_NUM; i++) {
        d = usar_norm ? a->norm[i] - b->norm[i] : a->num[i] - b->num[i];
        suma += d * d;
    }
    for (i = 0; i < NUM_CAT; i++) {
        if (a->cat[i] != b->cat[i]) {
            suma += 1.0;
        }
    }
    return sqrt(suma);
}

int buscar_vecinos(const Ejemplo *q, const Lista *train, int kmax, int usar_norm, Vecino *vec)
{
    const Ejemplo *p;
    int nv = 0, j;
    double d;

    if (kmax <= 0) {
        return 0;
    }
    for (p = train->cabeza; p != NULL; p = p->sig) {
        if (p == q) {
            continue; /* un ejemplo no se compara consigo mismo */
        }
        d = distancia(q, p, usar_norm);
        if (nv < kmax) {
            j = nv;
            nv++;
        } else if (d < vec[nv - 1].dist) {
            j = nv - 1;           /* sustituye al peor de los K actuales */
        } else {
            continue;
        }
        while (j > 0 && vec[j - 1].dist > d) {
            vec[j] = vec[j - 1];
            j--;
        }
        vec[j].e = p;
        vec[j].dist = d;
    }
    return nv;
}

int votar(const Vecino *vec, int k, const Config *cfg)
{
    double puntos[NUM_CLASES], suma[NUM_CLASES], minima[NUM_CLASES];
    double maxp = -1.0, valor, mejor_valor = GRANDE;
    int cuenta[NUM_CLASES];
    int i, c, mejor = -1;

    for (c = 0; c < NUM_CLASES; c++) {
        puntos[c] = 0.0;
        suma[c] = 0.0;
        minima[c] = GRANDE;
        cuenta[c] = 0;
    }
    for (i = 0; i < k; i++) {
        c = vec[i].e->clase;
        cuenta[c]++;
        suma[c] += vec[i].dist;
        if (vec[i].dist < minima[c]) {
            minima[c] = vec[i].dist;
        }
        puntos[c] += cfg->ponderado ? 1.0 / (vec[i].dist + EPS) : 1.0;
    }
    for (c = 0; c < NUM_CLASES; c++) {
        if (cuenta[c] > 0 && puntos[c] > maxp) {
            maxp = puntos[c];
        }
    }
    for (c = 0; c < NUM_CLASES; c++) {
        if (cuenta[c] > 0 && puntos[c] >= maxp - 1e-12) {   /* clase empatada en cabeza */
            valor = (cfg->desempate == DESEMPATE_MEDIA) ? suma[c] / cuenta[c] : minima[c];
            if (mejor < 0 || valor < mejor_valor) {
                mejor = c;
                mejor_valor = valor;
            }
        }
    }
    return mejor;
}

int clasificar(const Ejemplo *q, const Lista *train, int k, const Config *cfg, Vecino *vec)
{
    int nv = buscar_vecinos(q, train, k, cfg->usar_norm, vec);
    if (nv < 1) {
        return -1;
    }
    return votar(vec, nv < k ? nv : k, cfg);
}
