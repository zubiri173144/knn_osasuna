#include <stdio.h>
#include <stdlib.h>
#include "evaluacion.h"

void matriz_iniciar(Matriz *mat)
{
    int i, j;
    for (i = 0; i < NUM_CLASES; i++) {
        for (j = 0; j < NUM_CLASES; j++) {
            mat->m[i][j] = 0;
        }
    }
    mat->total = 0;
}

void matriz_anotar(Matriz *mat, int real, int predicha)
{
    mat->m[real][predicha]++;
    mat->total++;
}

double matriz_exactitud(const Matriz *mat)
{
    int c, aciertos = 0;
    if (mat->total == 0) {
        return 0.0;
    }
    for (c = 0; c < NUM_CLASES; c++) {
        aciertos += mat->m[c][c];
    }
    return (double)aciertos / mat->total;
}

int matriz_soporte(const Matriz *mat, int c)
{
    int j, s = 0;
    for (j = 0; j < NUM_CLASES; j++) {
        s += mat->m[c][j];
    }
    return s;
}

double matriz_precision(const Matriz *mat, int c)
{
    int i, s = 0;
    for (i = 0; i < NUM_CLASES; i++) {
        s += mat->m[i][c];
    }
    return s > 0 ? (double)mat->m[c][c] / s : 0.0;
}

double matriz_sensibilidad(const Matriz *mat, int c)
{
    int s = matriz_soporte(mat, c);
    return s > 0 ? (double)mat->m[c][c] / s : 0.0;
}

double matriz_f1(const Matriz *mat, int c)
{
    double p = matriz_precision(mat, c);
    double r = matriz_sensibilidad(mat, c);
    return (p + r) > 0.0 ? 2.0 * p * r / (p + r) : 0.0;
}

double matriz_f1_macro(const Matriz *mat)
{
    double s = 0.0;
    int c, n = 0;
    for (c = 0; c < NUM_CLASES; c++) {
        if (matriz_soporte(mat, c) > 0) {
            s += matriz_f1(mat, c);
            n++;
        }
    }
    return n > 0 ? s / n : 0.0;
}

void matriz_imprimir(const Matriz *mat)
{
    int i, j;
    printf("Matriz de confusion (filas = real, columnas = predicho):\n");
    printf("            ");
    for (j = 0; j < NUM_CLASES; j++) {
        printf("pred %c  ", letra_clase(j));
    }
    printf("\n");
    for (i = 0; i < NUM_CLASES; i++) {
        printf("  real %c    ", letra_clase(i));
        for (j = 0; j < NUM_CLASES; j++) {
            printf("%6d  ", mat->m[i][j]);
        }
        printf("\n");
    }
    printf("  Clase   Precision  Sensibilidad     F1   Soporte\n");
    for (i = 0; i < NUM_CLASES; i++) {
        printf("    %c      %6.3f       %6.3f    %6.3f   %5d\n", letra_clase(i),
               matriz_precision(mat, i), matriz_sensibilidad(mat, i), matriz_f1(mat, i),
               matriz_soporte(mat, i));
    }
    printf("  Exactitud = %.4f   F1 macro = %.4f   (%d ejemplos)\n", matriz_exactitud(mat),
           matriz_f1_macro(mat), mat->total);
}

double evaluar(const Lista *prueba, const Lista *train, int k, const Config *cfg, Matriz *mat)
{
    const Ejemplo *q;
    Vecino *vec;
    int pred;

    matriz_iniciar(mat);
    if (k < 1 || train->n < 1) {
        return 0.0;
    }
    vec = (Vecino *)malloc((size_t)k * sizeof(Vecino));
    if (vec == NULL) {
        return 0.0;
    }
    for (q = prueba->cabeza; q != NULL; q = q->sig) {
        pred = clasificar(q, train, k, cfg, vec);
        if (pred >= 0) {
            matriz_anotar(mat, q->clase, pred);
        }
    }
    free(vec);
    return matriz_exactitud(mat);
}

void exactitud_por_k(const Lista *prueba, const Lista *train, int kmax, const Config *cfg,
                     double *acc)
{
    int limite = (prueba == train) ? train->n - 1 : train->n;
    int *aciertos, k, nv, total = 0;
    Vecino *vec;
    const Ejemplo *q;

    for (k = 0; k <= kmax; k++) {
        acc[k] = -1.0;
    }
    if (limite < 1 || kmax < 1) {
        return;
    }
    if (kmax > limite) {
        kmax = limite;
    }
    aciertos = (int *)calloc((size_t)kmax + 1, sizeof(int));
    vec = (Vecino *)malloc((size_t)kmax * sizeof(Vecino));
    if (aciertos == NULL || vec == NULL) {
        free(aciertos);
        free(vec);
        return;
    }
    for (q = prueba->cabeza; q != NULL; q = q->sig) {
        nv = buscar_vecinos(q, train, kmax, cfg->usar_norm, vec);
        total++;
        for (k = 1; k <= nv && k <= kmax; k++) {
            if (votar(vec, k, cfg) == q->clase) {
                aciertos[k]++;
            }
        }
    }
    for (k = 1; k <= kmax; k++) {
        acc[k] = total > 0 ? (double)aciertos[k] / total : 0.0;
    }
    free(aciertos);
    free(vec);
}

int elegir_k(const Lista *train, int kmax, const Config *cfg, double *acc)
{
    int k, mejor = 1;
    if (kmax > train->n - 1) {
        kmax = train->n - 1;
    }
    if (kmax < 1) {
        return 0;
    }
    exactitud_por_k(train, train, kmax, cfg, acc);
    for (k = 2; k <= kmax; k++) {
        if (acc[k] > acc[mejor]) {
            mejor = k;
        }
    }
    return mejor;
}

double exactitud_mayoritaria(const Lista *train, const Lista *prueba, int *clase_mayoritaria)
{
    int cuenta[NUM_CLASES], cuenta_prueba[NUM_CLASES], c, mejor = 0;
    lista_contar_clases(train, cuenta);
    lista_contar_clases(prueba, cuenta_prueba);
    for (c = 1; c < NUM_CLASES; c++) {
        if (cuenta[c] > cuenta[mejor]) {
            mejor = c;
        }
    }
    if (clase_mayoritaria != NULL) {
        *clase_mayoritaria = mejor;
    }
    return prueba->n > 0 ? (double)cuenta_prueba[mejor] / prueba->n : 0.0;
}
