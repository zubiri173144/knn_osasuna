/*
 * evaluacion.h
 *
 * Matriz de confusion, metricas y eleccion de K (Partes 5 y 7).
 * Filas = clase real, columnas = clase predicha.
 *
 * Eleccion de K: leave-one-out sobre el entrenamiento (cada ejemplo se
 * clasifica con todos los demas, sin compararse consigo mismo). Se calculan
 * los K mas cercanos una sola vez por ejemplo con kmax y se vota para cada
 * k = 1..kmax, asi que probar muchos K cuesta casi lo mismo que probar uno.
 * Si varios K empatan en exactitud se queda el menor (modelo mas simple).
 * El conjunto de prueba nunca interviene en esta eleccion.
 */
#ifndef EVALUACION_H
#define EVALUACION_H

#include "knn.h"

typedef struct {
    int m[NUM_CLASES][NUM_CLASES];
    int total;
} Matriz;

void matriz_iniciar(Matriz *mat);
void matriz_anotar(Matriz *mat, int real, int predicha);
double matriz_exactitud(const Matriz *mat);
int matriz_soporte(const Matriz *mat, int c);
double matriz_precision(const Matriz *mat, int c);
double matriz_sensibilidad(const Matriz *mat, int c);
double matriz_f1(const Matriz *mat, int c);
double matriz_f1_macro(const Matriz *mat);
void matriz_imprimir(const Matriz *mat);

/*
 * Clasifica cada ejemplo de prueba con K=k usando train como base. Si prueba y
 * train son la misma lista, es leave-one-out. Devuelve la exactitud.
 */
double evaluar(const Lista *prueba, const Lista *train, int k, const Config *cfg, Matriz *mat);

/*
 * acc[k] = exactitud con K=k para k = 1..kmax (acc debe tener kmax+1 posiciones).
 * Los K inalcanzables (mayores que los vecinos disponibles) quedan a -1.
 */
void exactitud_por_k(const Lista *prueba, const Lista *train, int kmax, const Config *cfg,
                     double *acc);

/* K con mejor exactitud leave-one-out sobre train (el menor si hay empate). 0 si no se puede. */
int elegir_k(const Lista *train, int kmax, const Config *cfg, double *acc);

/* Exactitud de predecir siempre la clase mayoritaria de train sobre prueba (linea base). */
double exactitud_mayoritaria(const Lista *train, const Lista *prueba, int *clase_mayoritaria);

#endif
