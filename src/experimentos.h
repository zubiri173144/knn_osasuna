/*
 * experimentos.h
 *
 * Parte 9 (evolucion de la exactitud segun el tamano del entrenamiento y K) y
 * analisis critico (normalizacion, desempates, votos ponderados, variantes de
 * ENN, tiempos de ejecucion).
 *
 * Todos los resultados se miden sobre el conjunto de prueba SIN limpiar; K se
 * elige siempre con leave-one-out sobre el entrenamiento. Las tablas de la
 * Parte 9 usan el conjunto de prueba solo para dibujar curvas, no para elegir
 * ningun parametro.
 */
#ifndef EXPERIMENTOS_H
#define EXPERIMENTOS_H

#include <stdint.h>
#include "knn.h"

#define KMAX_ANALISIS 40

/*
 * Parte 9. Para tamanos del 10 % al 100 % del entrenamiento y K en
 * {1,3,5,7,11,15,21}: exactitud sobre prueba, sin ENN y con ENN. Para cada
 * tamano menor que el 100 % se promedian `repeticiones` subconjuntos al azar.
 * Escribe tambien ruta_csv (enn,tam,k,exactitud,tiempo_ms) para graficarlo.
 */
void experimento_evolucion(const Lista *train, const Lista *test, const Config *cfg, int k_enn,
                           int repeticiones, uint32_t semilla, const char *ruta_csv);

/* Analisis critico completo. train y test deben venir normalizados con min-max. */
void experimento_analisis(Lista *train, Lista *test, uint32_t semilla);

#endif
