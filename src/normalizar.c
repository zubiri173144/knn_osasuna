#include <stdio.h>
#include <stdlib.h>
#include "normalizar.h"

int comparar_reales(const void *a, const void *b)
{
    double x = *(const double *)a;
    double y = *(const double *)b;
    return (x > y) - (x < y);
}

double normalizar_valor(double v, double mn, double mx, int recortar)
{
    double x;
    if (mx <= mn) {
        return 0.0; /* atributo constante */
    }
    x = (v - mn) / (mx - mn);
    if (recortar) {
        if (x < 0.0) x = 0.0;
        if (x > 1.0) x = 1.0;
    }
    return x;
}

void escala_calcular(const Lista *train, Escala *esc, double percentil)
{
    int n = train->n, j, i, lo;
    double *v;
    const Ejemplo *p;

    esc->recortar = (percentil > 0.0 && percentil < 50.0);
    esc->percentil = esc->recortar ? percentil : 0.0;
    for (j = 0; j < NUM_NUM; j++) {
        esc->min[j] = 0.0;
        esc->max[j] = 1.0;
    }
    if (n == 0) {
        return;
    }
    v = (double *)malloc((size_t)n * sizeof(double));
    if (v == NULL) {
        return;
    }
    for (j = 0; j < NUM_NUM; j++) {
        i = 0;
        for (p = train->cabeza; p != NULL; p = p->sig) {
            v[i++] = p->num[j];
        }
        qsort(v, (size_t)n, sizeof(double), comparar_reales);
        if (esc->recortar) {
            lo = (int)(esc->percentil / 100.0 * (n - 1));
            esc->min[j] = v[lo];
            esc->max[j] = v[(n - 1) - lo];
        } else {
            esc->min[j] = v[0];
            esc->max[j] = v[n - 1];
        }
    }
    free(v);
}

void normalizar_ejemplo(Ejemplo *e, const Escala *esc)
{
    int j;
    for (j = 0; j < NUM_NUM; j++) {
        e->norm[j] = normalizar_valor(e->num[j], esc->min[j], esc->max[j], esc->recortar);
    }
}

void normalizar_lista(Lista *l, const Escala *esc)
{
    Ejemplo *p;
    for (p = l->cabeza; p != NULL; p = p->sig) {
        normalizar_ejemplo(p, esc);
    }
}

void escala_imprimir(const Escala *esc)
{
    int j;
    printf("Escala (%s):\n", esc->recortar ? "min-max recortada" : "min-max");
    for (j = 0; j < NUM_NUM; j++) {
        printf("  %-12s min = %8.3f   max = %8.3f%s\n", nombre_num(j), esc->min[j], esc->max[j],
               esc->max[j] <= esc->min[j] ? "   (constante)" : "");
    }
}
