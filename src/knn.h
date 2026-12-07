/*
 * knn.h
 *
 * Algoritmo K-NN (voraz): para clasificar un ejemplo se calcula su distancia a
 * todos los del entrenamiento y se queda, de forma voraz, con los K mas
 * cercanos; despues vota la clase.
 *
 * Distancia (enunciado, seccion 3.3):
 *   - numerico (normalizado): d = diferencia de valores
 *   - categorico:             d = 0 si coinciden, 1 si difieren
 *   - D = raiz de la suma de d^2
 *
 * Coste de clasificar un ejemplo: O(N * n + N * K) con N ejemplos de
 * entrenamiento y n atributos (la insercion ordenada en el vector de K
 * vecinos cuesta O(K) en el peor caso).
 *
 * Un ejemplo NO se compara consigo mismo (se excluye por puntero), asi que el
 * mismo codigo sirve para leave-one-out sobre el entrenamiento.
 *
 * Votacion y desempates (decision de diseno):
 *   - Voto simple: gana la clase con mas vecinos entre los K.
 *   - Voto ponderado (opcional): cada vecino pesa 1/(d+eps).
 *   - Empate entre clases:
 *       DESEMPATE_MINIMA: gana la clase cuyo vecino mas proximo esta mas cerca.
 *       DESEMPATE_MEDIA:  gana la clase con menor distancia media entre sus
 *                         vecinos dentro de los K.
 *     Con tres clases el empate es posible incluso con K impar (p. ej. K=3 con
 *     un voto para cada clase), asi que la regla importa.
 */
#ifndef KNN_H
#define KNN_H

#include "ejemplo.h"

#define DESEMPATE_MINIMA 0
#define DESEMPATE_MEDIA 1

typedef struct {
    int usar_norm;   /* 1: distancia sobre atributos normalizados; 0: sobre los originales */
    int ponderado;   /* 1: votos ponderados por 1/distancia */
    int desempate;   /* DESEMPATE_MINIMA o DESEMPATE_MEDIA */
} Config;

typedef struct {
    const Ejemplo *e;
    double dist;
} Vecino;

double distancia(const Ejemplo *a, const Ejemplo *b, int usar_norm);

/*
 * Rellena vec (capacidad >= kmax) con los kmax vecinos mas cercanos de q en
 * train, ordenados de menor a mayor distancia, excluyendo a q. Devuelve cuantos
 * ha encontrado (menos que kmax solo si train tiene pocos ejemplos).
 */
int buscar_vecinos(const Ejemplo *q, const Lista *train, int kmax, int usar_norm, Vecino *vec);

/* Clase ganadora entre los k primeros vecinos de vec (ya ordenados). */
int votar(const Vecino *vec, int k, const Config *cfg);

/* Busca los k vecinos y vota. Devuelve la clase predicha, o -1 si train esta vacio. */
int clasificar(const Ejemplo *q, const Lista *train, int k, const Config *cfg, Vecino *vec);

#endif
