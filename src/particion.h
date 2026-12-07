/*
 * particion.h
 *
 * Particion entrenamiento / prueba aleatoria, reproducible (semilla fija) y
 * estratificada (mantiene la proporcion de G/E/P en ambos conjuntos).
 *
 * Se usa un generador propio (xorshift32) en vez de rand()/srand(): da la
 * misma particion en cualquier sistema y no necesita estado global.
 */
#ifndef PARTICION_H
#define PARTICION_H

#include <stdint.h>
#include "ejemplo.h"

uint32_t siguiente_aleatorio(uint32_t *estado);

/*
 * Reparte los nodos de todos entre train y test (prop_train = 0.8 -> 80 %).
 * Los nodos se MUEVEN (no se copian): todos queda vacia. Devuelve 1 si va bien.
 * train y test deben estar iniciadas.
 */
int dividir_estratificado(Lista *todos, Lista *train, Lista *test, double prop_train,
                          uint32_t semilla);

/* Copia en destino m ejemplos de origen elegidos al azar. Devuelve cuantos copio. */
int submuestra_aleatoria(const Lista *origen, Lista *destino, int m, uint32_t *estado);

#endif
