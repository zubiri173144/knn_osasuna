/*
 * enn.h
 *
 * Algoritmo de Wilson (Edited Nearest Neighbors), Parte 8.
 * Dos fases, para que el resultado no dependa del orden del dataset:
 *   1. Marcado: cada ejemplo se clasifica con K-NN usando TODO el resto del
 *      entrenamiento (sin compararse consigo mismo). Si la clase predicha no
 *      coincide con la real, se marca.
 *   2. Eliminacion: cuando todos han sido evaluados, se eliminan los marcados.
 * Solo se aplica al entrenamiento; el conjunto de prueba nunca se limpia.
 *
 * Coste: fase 1 = N busquedas de vecinos = O(N^2 * n); fase 2 = O(N) porque
 * borrar un nodo de la lista enlazada durante el recorrido es O(1).
 */
#ifndef ENN_H
#define ENN_H

#include "knn.h"

/* Devuelve cuantos ejemplos elimina (y cuantos de cada clase), o -1 si K no es valido. */
int enn(Lista *train, int k, const Config *cfg, int eliminados_por_clase[NUM_CLASES]);

/* ENN repetido hasta que no elimine nada o se alcance max_iter. Devuelve el total eliminado. */
int enn_repetido(Lista *train, int k, const Config *cfg, int max_iter, int *iteraciones,
                 int eliminados_por_clase[NUM_CLASES]);

#endif
