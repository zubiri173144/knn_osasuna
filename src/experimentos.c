#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "experimentos.h"
#include "evaluacion.h"
#include "enn.h"
#include "normalizar.h"
#include "particion.h"

#define NUM_KS 7

double milisegundos(clock_t inicio)
{
    return (double)(clock() - inicio) / CLOCKS_PER_SEC * 1000.0;
}

/* ------------------------------ Parte 9 ------------------------------ */

void experimento_evolucion(const Lista *train, const Lista *test, const Config *cfg, int k_enn,
                           int repeticiones, uint32_t semilla, const char *ruta_csv)
{
    int ks[NUM_KS] = {1, 3, 5, 7, 11, 15, 21};
    int kmax = 21, con_enn, f, r, i, m, reps, quitados, tam_enn;
    int validos[NUM_KS], por_clase[NUM_CLASES];
    double acc[22], suma[NUM_KS], tiempo, suma_tam;
    uint32_t estado = semilla;
    clock_t inicio;
    Lista sub;
    FILE *csv = fopen(ruta_csv, "w");

    if (csv != NULL) {
        fprintf(csv, "enn,tam,k,exactitud,tiempo_ms\n");
    }
    for (con_enn = 0; con_enn <= 1; con_enn++) {
        printf("\nExactitud sobre prueba (%d ejemplos) segun el tamano del entrenamiento y K\n",
               test->n);
        if (con_enn) {
            printf("CON ENN (K de ENN = %d)", k_enn);
        } else {
            printf("SIN ENN");
        }
        printf(", media de %d subconjuntos al azar salvo el 100 %%\n", repeticiones);
        printf("   tam");
        if (con_enn) {
            printf(" (tras ENN)");
        }
        for (i = 0; i < NUM_KS; i++) {
            printf("   K=%-2d", ks[i]);
        }
        printf("   t(ms)\n");
        for (f = 1; f <= 10; f++) {
            m = (train->n * f) / 10;
            if (m < 2) {
                continue;
            }
            reps = (f == 10) ? 1 : repeticiones;
            for (i = 0; i < NUM_KS; i++) {
                suma[i] = 0.0;
                validos[i] = 0;
            }
            tiempo = 0.0;
            suma_tam = 0.0;
            for (r = 0; r < reps; r++) {
                lista_iniciar(&sub);
                if (f == 10) {
                    lista_copiar(train, &sub);
                } else {
                    submuestra_aleatoria(train, &sub, m, &estado);
                }
                inicio = clock();
                if (con_enn) {
                    quitados = enn(&sub, k_enn, cfg, por_clase);
                    (void)quitados;
                }
                exactitud_por_k(test, &sub, kmax, cfg, acc);
                tiempo += milisegundos(inicio);
                suma_tam += sub.n;
                for (i = 0; i < NUM_KS; i++) {
                    if (acc[ks[i]] >= 0.0) {
                        suma[i] += acc[ks[i]];
                        validos[i]++;
                    }
                }
                lista_liberar(&sub);
            }
            tam_enn = (int)(suma_tam / reps + 0.5);
            printf("  %4d", m);
            if (con_enn) {
                printf(" (%4d)  ", tam_enn);
            }
            for (i = 0; i < NUM_KS; i++) {
                if (validos[i] > 0) {
                    printf("  %.3f", suma[i] / validos[i]);
                    if (csv != NULL) {
                        fprintf(csv, "%d,%d,%d,%.6f,%.4f\n", con_enn, m, ks[i],
                                suma[i] / validos[i], tiempo / reps);
                    }
                } else {
                    printf("     - ");
                }
            }
            printf("  %6.2f\n", tiempo / reps);
        }
    }
    if (csv != NULL) {
        fclose(csv);
        printf("\nDatos guardados en %s (se pueden dibujar con scripts/graficar.py)\n", ruta_csv);
    }
}

/* ----------------------------- Analisis ------------------------------ */

/* Elige K por leave-one-out en train y evalua en prueba; imprime una linea resumen. */
void resumir_variante(const char *etiqueta, const Lista *train, const Lista *prueba,
                      const Config *cfg)
{
    double acc_k[KMAX_ANALISIS + 1], acc_prueba;
    int kmax = KMAX_ANALISIS, k;
    Matriz mat;

    if (kmax > train->n - 1) {
        kmax = train->n - 1;
    }
    k = elegir_k(train, kmax, cfg, acc_k);
    if (k < 1) {
        printf("  %-40s (entrenamiento demasiado pequeno)\n", etiqueta);
        return;
    }
    acc_prueba = evaluar(prueba, train, k, cfg, &mat);
    printf("  %-40s K=%2d  LOO=%.4f  prueba=%.4f  F1macro=%.3f  sens G/E/P=%.2f/%.2f/%.2f\n",
           etiqueta, k, acc_k[k], acc_prueba, matriz_f1_macro(&mat), matriz_sensibilidad(&mat, 0),
           matriz_sensibilidad(&mat, 1), matriz_sensibilidad(&mat, 2));
}

void experimento_analisis(Lista *train, Lista *test, uint32_t semilla)
{
    Config cfg;
    Escala esc;
    Lista copia, sub;
    Matriz mat;
    int por_clase[NUM_CLASES], i, quitados, iteraciones, clase_may, reps, r, n;
    int ks_enn[3] = {3, 5, 7};
    double fracciones[4] = {0.25, 0.5, 0.75, 1.0};
    double acc_may, t;
    char etiqueta[80];
    clock_t inicio;
    uint32_t estado = semilla;

    cfg.usar_norm = 1;
    cfg.ponderado = 0;
    cfg.desempate = DESEMPATE_MINIMA;

    acc_may = exactitud_mayoritaria(train, test, &clase_may);
    printf("\n[0] Linea base: predecir siempre la clase mayoritaria (%c): exactitud prueba = %.4f\n",
           letra_clase(clase_may), acc_may);
    printf("    Cualquier modelo debe superar esto para haber aprendido algo.\n");

    /* A. Normalizacion */
    printf("\n[A] Normalizacion (K elegido por leave-one-out en entrenamiento)\n");
    cfg.usar_norm = 0;
    resumir_variante("sin normalizar", train, test, &cfg);
    cfg.usar_norm = 1;
    escala_calcular(train, &esc, 0.0);
    normalizar_lista(train, &esc);
    normalizar_lista(test, &esc);
    resumir_variante("min-max", train, test, &cfg);
    escala_calcular(train, &esc, 5.0);
    normalizar_lista(train, &esc);
    normalizar_lista(test, &esc);
    resumir_variante("min-max recortada (percentiles 5-95)", train, test, &cfg);
    escala_calcular(train, &esc, 0.0);   /* se deja el min-max clasico para el resto */
    normalizar_lista(train, &esc);
    normalizar_lista(test, &esc);

    /* B. Desempate y votos ponderados */
    printf("\n[B] Regla de desempate y votos ponderados (con min-max)\n");
    for (i = 0; i < 4; i++) {
        cfg.desempate = (i % 2 == 0) ? DESEMPATE_MINIMA : DESEMPATE_MEDIA;
        cfg.ponderado = (i >= 2);
        snprintf(etiqueta, sizeof(etiqueta), "%s, %s",
                 cfg.desempate == DESEMPATE_MINIMA ? "desempate: vecino mas proximo"
                                                   : "desempate: distancia media",
                 cfg.ponderado ? "ponderado" : "voto simple");
        resumir_variante(etiqueta, train, test, &cfg);
    }
    cfg.desempate = DESEMPATE_MINIMA;
    cfg.ponderado = 0;

    /* C. Variantes de ENN */
    printf("\n[C] Algoritmo de Wilson (ENN)\n");
    resumir_variante("sin ENN", train, test, &cfg);
    for (i = 0; i < 3; i++) {
        lista_iniciar(&copia);
        lista_copiar(train, &copia);
        quitados = enn(&copia, ks_enn[i], &cfg, por_clase);
        if (quitados >= 0) {
            snprintf(etiqueta, sizeof(etiqueta), "ENN K=%d (quita %d: G%d E%d P%d)", ks_enn[i],
                     quitados, por_clase[0], por_clase[1], por_clase[2]);
            resumir_variante(etiqueta, &copia, test, &cfg);
        }
        lista_liberar(&copia);
    }
    lista_iniciar(&copia);
    lista_copiar(train, &copia);
    quitados = enn_repetido(&copia, 3, &cfg, 5, &iteraciones, por_clase);
    snprintf(etiqueta, sizeof(etiqueta), "ENN K=3 repetido x%d (quita %d)", iteraciones, quitados);
    resumir_variante(etiqueta, &copia, test, &cfg);
    lista_liberar(&copia);

    /* D. Tiempos */
    printf("\n[D] Tiempo de ejecucion: leave-one-out con K=5 sobre un subconjunto del entrenamiento\n");
    printf("      N   t(ms) por pasada   t / N^2 (ns)\n");
    for (i = 0; i < 4; i++) {
        n = (int)(train->n * fracciones[i]);
        if (n < 6) {
            continue;
        }
        lista_iniciar(&sub);
        submuestra_aleatoria(train, &sub, n, &estado);
        reps = 20;
        inicio = clock();
        for (r = 0; r < reps; r++) {
            evaluar(&sub, &sub, 5, &cfg, &mat);
        }
        t = milisegundos(inicio) / reps;
        printf("  %5d   %14.3f   %12.1f\n", sub.n, t, t * 1e6 / ((double)sub.n * sub.n));
        lista_liberar(&sub);
    }
    printf("  Si t / N^2 es aproximadamente constante, el coste crece de forma cuadratica:\n");
    printf("  cada ejemplo se compara con los demas (cuello de botella: calculo de distancias).\n");
}
