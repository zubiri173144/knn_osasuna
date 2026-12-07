/*
 * main.c
 *
 * K-NN y algoritmo de Wilson (ENN) para predecir el resultado (G/E/P) de los
 * partidos de Osasuna con informacion anterior al partido.
 *
 * COMPILAR:  make   (equivale a compilar todos los .c de src con -Wall -Wextra y -lm)
 * EJECUTAR:  ./knn <modo> <dataset.csv> [K] [semilla] [indice]
 *
 * Modos (cada uno corresponde a una parte del enunciado):
 *   datos       Partes 1-3  lectura, informe, particion y normalizacion
 *   uno1        Parte 4     un ejemplo de prueba con K=1
 *   conjunto1   Parte 5     conjunto con K=1 (leave-one-out en train y prueba)
 *   unok        Parte 6     un ejemplo de prueba con K=k      (K por defecto 5)
 *   conjuntok   Parte 7     elige K con el train y evalua en prueba
 *   enn         Parte 8     ENN en dos fases y su efecto en la prueba (K por defecto 3)
 *   evolucion   Parte 9     exactitud segun tamano del train y K
 *   analisis    Analisis critico (normalizacion, desempates, ENN, tiempos)
 *   todo        Todo lo anterior
 *
 * Flujo (enunciado, seccion 3.6): dividir 80/20 con semilla -> min y max solo
 * con el train -> normalizar -> ENN solo sobre el train -> elegir K con el
 * train -> evaluar una vez en la prueba (que nunca se limpia).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ejemplo.h"
#include "lectura.h"
#include "normalizar.h"
#include "knn.h"
#include "evaluacion.h"
#include "enn.h"
#include "particion.h"
#include "experimentos.h"

#define SEMILLA_DEFECTO 42u
#define PROP_TRAIN 0.8
#define K_ENN_DEFECTO 3
#define K_UNOK_DEFECTO 5

typedef struct {
    Lista train;
    Lista test;
    Escala esc;
    InformeLectura inf;
    int total;
} Datos;

/* ------------------------------ AUXILIARES ------------------------------ */

void imprimir_reparto(const char *titulo, const Lista *l)
{
    int cuenta[NUM_CLASES], c;
    lista_contar_clases(l, cuenta);
    printf("  %-12s %4d ejemplos:", titulo, l->n);
    for (c = 0; c < NUM_CLASES; c++) {
        printf("  %c=%d (%.1f%%)", letra_clase(c), cuenta[c],
               l->n > 0 ? 100.0 * cuenta[c] / l->n : 0.0);
    }
    printf("\n");
}

/* Parte 1-3: carga, divide y normaliza. Devuelve 1 si va bien. */
int preparar_datos(const char *ruta, uint32_t semilla, Datos *d)
{
    Lista todos;
    int n;

    lista_iniciar(&todos);
    lista_iniciar(&d->train);
    lista_iniciar(&d->test);
    n = cargar_csv(ruta, &todos, &d->inf);
    if (n == -1) {
        fprintf(stderr, "No se puede abrir %s\n", ruta);
        return 0;
    }
    if (n < 0) {
        fprintf(stderr, "No se puede leer %s (faltan columnas o memoria)\n", ruta);
        lista_liberar(&todos);
        return 0;
    }
    if (n < 10) {
        fprintf(stderr, "Hay muy pocos ejemplos validos (%d)\n", n);
        lista_liberar(&todos);
        return 0;
    }
    d->total = n;
    if (!dividir_estratificado(&todos, &d->train, &d->test, PROP_TRAIN, semilla)) {
        fprintf(stderr, "No se puede dividir el dataset\n");
        lista_liberar(&todos);
        return 0;
    }
    lista_liberar(&todos);
    escala_calcular(&d->train, &d->esc, 0.0);   /* solo con el entrenamiento */
    normalizar_lista(&d->train, &d->esc);
    normalizar_lista(&d->test, &d->esc);        /* con min y max del entrenamiento */
    return 1;
}

void liberar_datos(Datos *d)
{
    lista_liberar(&d->train);
    lista_liberar(&d->test);
}

void imprimir_linea_base(const Datos *d)
{
    int clase;
    double acc = exactitud_mayoritaria(&d->train, &d->test, &clase);
    printf("Linea base (siempre la clase mayoritaria, %c): exactitud en prueba = %.4f\n",
           letra_clase(clase), acc);
}

/* ------------------------------- MODOS ---------------------------------- */

void modo_datos(const Datos *d, uint32_t semilla)
{
    int i;
    const Ejemplo *p;

    printf("=== Partes 1-3: datos, particion y normalizacion ===\n");
    printf("Ejemplos validos: %d   descartados (ausentes/erroneos): %d\n", d->inf.leidas,
           d->inf.descartadas);
    printf("Columnas en el CSV: %d (separador '%c')\n", d->inf.columnas,
           d->inf.separador == '\t' ? 'T' : d->inf.separador);
    printf("Atributos: %d numericos (", NUM_NUM);
    for (i = 0; i < NUM_NUM; i++) printf("%s%s", i ? ", " : "", nombre_num(i));
    printf(") y %d categoricos (", NUM_CAT);
    for (i = 0; i < NUM_CAT; i++) printf("%s%s", i ? ", " : "", nombre_cat(i));
    printf(")\nClases: %d (G victoria, E empate, P derrota)\n", NUM_CLASES);
    printf("Reparto de clases (semilla %u):\n", (unsigned)semilla);
    imprimir_reparto("entrenamiento", &d->train);
    imprimir_reparto("prueba", &d->test);
    printf("\n");
    escala_imprimir(&d->esc);
    printf("\nPrimeros ejemplos del entrenamiento (originales / normalizados):\n");
    for (p = d->train.cabeza, i = 0; p != NULL && i < 5; p = p->sig, i++) {
        printf("  orig: ");
        ejemplo_imprimir(p, 0);
        printf("  norm: ");
        ejemplo_imprimir(p, 1);
    }
}

void modo_uno(const Datos *d, int k, int indice)
{
    const Ejemplo *q = lista_nodo(&d->test, indice);
    Config cfg = {1, 0, DESEMPATE_MINIMA};
    Vecino *vec;
    int pred, nv, i;

    if (q == NULL) {
        fprintf(stderr, "No existe el ejemplo de prueba %d (hay %d)\n", indice, d->test.n);
        return;
    }
    if (k > d->train.n) k = d->train.n;
    vec = (Vecino *)malloc((size_t)k * sizeof(Vecino));
    if (vec == NULL) return;
    pred = clasificar(q, &d->train, k, &cfg, vec);
    nv = k;

    printf("=== Parte %d: clasificar un ejemplo nuevo con K=%d ===\n", k == 1 ? 4 : 6, k);
    printf("Ejemplo a clasificar (prueba #%d): ", indice);
    ejemplo_imprimir(q, 0);
    if (k == 1) {
        printf("Ejemplo mas proximo: e = %d\n", lista_indice(&d->train, vec[0].e));
        printf("   ");
        ejemplo_imprimir(vec[0].e, 0);
        printf("Distancia minima = %.6f\n", vec[0].dist);
    } else {
        printf("Los %d vecinos mas cercanos:\n", nv);
        for (i = 0; i < nv; i++) {
            printf("  %2d) e = %-4d dist = %.6f  clase %c   ", i + 1,
                   lista_indice(&d->train, vec[i].e), vec[i].dist, letra_clase(vec[i].e->clase));
            ejemplo_imprimir(vec[i].e, 0);
        }
    }
    printf("Prediccion: Class = %c\n", letra_clase(pred));
    printf("Clase real: %c\n", letra_clase(q->clase));
    printf("Exito de la prediccion = %s\n", pred == q->clase ? "True" : "False");
    free(vec);
}

void modo_conjunto1(const Datos *d)
{
    Config cfg = {1, 0, DESEMPATE_MINIMA};
    Matriz mat;

    printf("=== Parte 5: clasificar un conjunto con K=1 ===\n");
    printf("\nEntrenamiento, leave-one-out (cada ejemplo contra todos los demas, sin compararse\n"
           "consigo mismo):\n");
    evaluar(&d->train, &d->train, 1, &cfg, &mat);
    matriz_imprimir(&mat);
    printf("\nPrueba (K=1, base = entrenamiento):\n");
    evaluar(&d->test, &d->train, 1, &cfg, &mat);
    matriz_imprimir(&mat);
    printf("\n");
    imprimir_linea_base(d);
}

void modo_conjuntok(const Datos *d)
{
    Config cfg = {1, 0, DESEMPATE_MINIMA};
    double acc[KMAX_ANALISIS + 1];
    int kmax = KMAX_ANALISIS, k, mejor;
    Matriz mat;

    if (kmax > d->train.n - 1) kmax = d->train.n - 1;
    printf("=== Parte 7: eleccion de K y evaluacion final ===\n");
    mejor = elegir_k(&d->train, kmax, &cfg, acc);
    printf("Exactitud leave-one-out en entrenamiento segun K:\n");
    for (k = 1; k <= kmax; k++) {
        printf("  K=%2d %.4f%s", k, acc[k], k == mejor ? "*" : " ");
        if (k % 5 == 0 || k == kmax) {
            printf("\n");
        }
    }
    printf("  (* = mejor)\n");
    printf("\nK elegido = %d\n", mejor);
    printf("\nEvaluacion final en prueba con K=%d (se usa una sola vez):\n", mejor);
    evaluar(&d->test, &d->train, mejor, &cfg, &mat);
    matriz_imprimir(&mat);
    printf("\n");
    imprimir_linea_base(d);
}

void modo_enn(const Datos *d, int k_enn)
{
    Config cfg = {1, 0, DESEMPATE_MINIMA};
    Lista limpio;
    double acc_k[KMAX_ANALISIS + 1];
    int por_clase[NUM_CLASES], antes[NUM_CLASES], despues[NUM_CLASES], c, quitados, kmax, k1, k2;
    Matriz m1, m2;

    printf("=== Parte 8: algoritmo de Wilson (ENN, K=%d) ===\n", k_enn);
    lista_iniciar(&limpio);
    if (!lista_copiar(&d->train, &limpio)) {
        fprintf(stderr, "Sin memoria\n");
        lista_liberar(&limpio);
        return;
    }
    lista_contar_clases(&limpio, antes);
    quitados = enn(&limpio, k_enn, &cfg, por_clase);
    if (quitados < 0) {
        fprintf(stderr, "K de ENN no valido para este entrenamiento\n");
        lista_liberar(&limpio);
        return;
    }
    lista_contar_clases(&limpio, despues);
    printf("Entrenamiento: %d -> %d ejemplos (se eliminan %d, %.1f%%)\n", d->train.n, limpio.n,
           quitados, 100.0 * quitados / d->train.n);
    for (c = 0; c < NUM_CLASES; c++) {
        printf("  clase %c: %3d -> %3d   (elimina %d, %.1f%% de su clase)\n", letra_clase(c),
               antes[c], despues[c], por_clase[c],
               antes[c] > 0 ? 100.0 * por_clase[c] / antes[c] : 0.0);
    }
    kmax = KMAX_ANALISIS;
    if (kmax > d->train.n - 1) kmax = d->train.n - 1;
    k1 = elegir_k(&d->train, kmax, &cfg, acc_k);
    printf("\nSIN ENN: K elegido = %d (LOO %.4f). Resultado en prueba:\n", k1, acc_k[k1]);
    evaluar(&d->test, &d->train, k1, &cfg, &m1);
    matriz_imprimir(&m1);
    kmax = KMAX_ANALISIS;
    if (kmax > limpio.n - 1) kmax = limpio.n - 1;
    k2 = elegir_k(&limpio, kmax, &cfg, acc_k);
    printf("\nCON ENN: K elegido = %d (LOO %.4f; esta cifra es optimista, ver README).\n"
           "Resultado en prueba (sin limpiar):\n", k2, acc_k[k2]);
    evaluar(&d->test, &limpio, k2, &cfg, &m2);
    matriz_imprimir(&m2);
    printf("\nCambio de exactitud en prueba: %.4f -> %.4f (%+.4f)\n", matriz_exactitud(&m1),
           matriz_exactitud(&m2), matriz_exactitud(&m2) - matriz_exactitud(&m1));
    for (c = 0; c < NUM_CLASES; c++) {
        printf("  sensibilidad clase %c: %.3f -> %.3f\n", letra_clase(c),
               matriz_sensibilidad(&m1, c), matriz_sensibilidad(&m2, c));
    }
    lista_liberar(&limpio);
}

void modo_evolucion(const Datos *d, uint32_t semilla, int k_enn)
{
    Config cfg = {1, 0, DESEMPATE_MINIMA};
    printf("=== Parte 9: evolucion de la exactitud ===\n");
    experimento_evolucion(&d->train, &d->test, &cfg, k_enn, 5, semilla, "salida_evolucion.csv");
}

/* --------------------------------- MAIN --------------------------------- */

int main(int argc, char **argv)
{
    Datos d;
    const char *modo;
    int k = 0, indice = 0, ok;
    uint32_t semilla = SEMILLA_DEFECTO;

    if (argc < 3) {
        printf("Uso: %s <modo> <dataset.csv> [K] [semilla] [indice]\n", argv[0]);
        printf("Modos: datos uno1 conjunto1 unok conjuntok enn evolucion analisis todo\n");
        return 1;
    }
    modo = argv[1];
    if (argc > 3) k = atoi(argv[3]);
    if (argc > 4) semilla = (uint32_t)strtoul(argv[4], NULL, 10);
    if (argc > 5) indice = atoi(argv[5]);

    if (!preparar_datos(argv[2], semilla, &d)) {
        return 1;
    }
    ok = 1;
    if (strcmp(modo, "datos") == 0) {
        modo_datos(&d, semilla);
    } else if (strcmp(modo, "uno1") == 0) {
        modo_uno(&d, 1, indice);
    } else if (strcmp(modo, "conjunto1") == 0) {
        modo_conjunto1(&d);
    } else if (strcmp(modo, "unok") == 0) {
        modo_uno(&d, k > 0 ? k : K_UNOK_DEFECTO, indice);
    } else if (strcmp(modo, "conjuntok") == 0) {
        modo_conjuntok(&d);
    } else if (strcmp(modo, "enn") == 0) {
        modo_enn(&d, k > 0 ? k : K_ENN_DEFECTO);
    } else if (strcmp(modo, "evolucion") == 0) {
        modo_evolucion(&d, semilla, k > 0 ? k : K_ENN_DEFECTO);
    } else if (strcmp(modo, "analisis") == 0) {
        printf("=== Analisis critico ===\n");
        experimento_analisis(&d.train, &d.test, semilla);
    } else if (strcmp(modo, "todo") == 0) {
        modo_datos(&d, semilla);
        printf("\n");
        modo_uno(&d, 1, indice);
        printf("\n");
        modo_conjunto1(&d);
        printf("\n");
        modo_uno(&d, k > 0 ? k : K_UNOK_DEFECTO, indice);
        printf("\n");
        modo_conjuntok(&d);
        printf("\n");
        modo_enn(&d, k > 0 ? k : K_ENN_DEFECTO);
        printf("\n");
        modo_evolucion(&d, semilla, k > 0 ? k : K_ENN_DEFECTO);
        printf("\n=== Analisis critico ===");
        experimento_analisis(&d.train, &d.test, semilla);
    } else {
        fprintf(stderr, "Modo desconocido: %s\n", modo);
        ok = 0;
    }
    liberar_datos(&d);
    return ok ? 0 : 1;
}
