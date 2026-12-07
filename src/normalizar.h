/*
 * normalizar.h
 *
 * Normalizacion min-max de los atributos numericos:
 *      v' = (v - min) / (max - min)
 * min y max se calculan SOLO con el conjunto de entrenamiento y se guardan en
 * una Escala para normalizar despues cualquier ejemplo nuevo (el de prueba
 * puede quedar un poco fuera de [0,1]: no es un error).
 *
 * Variante recortada (mitigacion de outliers): si percentil > 0, min y max son
 * los percentiles p y 100-p del entrenamiento y el valor normalizado se
 * recorta a [0,1]. Con percentil = 0 es el min-max clasico.
 *
 * Atributo constante (max == min): la formula divide entre cero; se normaliza
 * a 0 para todos los ejemplos (no aporta distancia).
 */
#ifndef NORMALIZAR_H
#define NORMALIZAR_H

#include "ejemplo.h"

typedef struct {
    double min[NUM_NUM];
    double max[NUM_NUM];
    int recortar;
    double percentil;
} Escala;

double normalizar_valor(double v, double mn, double mx, int recortar);
void escala_calcular(const Lista *train, Escala *esc, double percentil);
void normalizar_ejemplo(Ejemplo *e, const Escala *esc);
void normalizar_lista(Lista *l, const Escala *esc);
void escala_imprimir(const Escala *esc);

#endif
