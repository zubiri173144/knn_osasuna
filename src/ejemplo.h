/*
 * ejemplo.h
 *
 * Tipos del problema y estructura de datos dinamica: lista simple enlazada
 * con puntero a la cola.
 *
 * Por que una lista enlazada (justificacion y costes, N = numero de ejemplos):
 *   - insertar al final ........ O(1)  (puntero a la cola)
 *   - recorrer .................. O(N)  (K-NN y ENN solo recorren, nunca
 *                                       necesitan acceso aleatorio)
 *   - eliminar un nodo ya localizado durante un recorrido .... O(1)
 *     (ENN elimina cientos de ejemplos: con un vector cada borrado
 *      desplazaria los elementos, O(N), y el total seria O(N * eliminados))
 *   - acceso por posicion ....... O(N)  (se usa solo para mostrar ejemplos)
 * El tamano no hace falta conocerlo de antemano y se libera nodo a nodo.
 *
 * Convenciones del codigo: funciones (devuelven un valor) y acciones (void);
 * sin funciones static ni variables globales.
 */
#ifndef EJEMPLO_H
#define EJEMPLO_H

#define MAX_NOMBRE 40
#define MAX_TEMPORADA 16
#define NUM_NUM 6      /* atributos numericos   */
#define NUM_CAT 2      /* atributos categoricos */
#define NUM_CLASES 3   /* G, E, P               */

/* Indices de las clases: 0 = G (victoria), 1 = E (empate), 2 = P (derrota) */

typedef struct Ejemplo {
    char temporada[MAX_TEMPORADA];   /* solo identificacion */
    int jornada;                     /* solo identificacion */
    char rival[MAX_NOMBRE];          /* solo identificacion */
    int cat[NUM_CAT];                /* 0: local (0/1)   1: nivel (0 grande, 1 medio, 2 peque) */
    double num[NUM_NUM];             /* valores originales: pos_osasuna, pos_rival,
                                        pts_ult5, gf_ult5, gc_ult5, descanso */
    double norm[NUM_NUM];            /* valores normalizados (min-max del train) */
    int clase;                       /* 0, 1 o 2 */
    int marca;                       /* la usa ENN para marcar antes de eliminar */
    struct Ejemplo *sig;
} Ejemplo;

typedef struct {
    Ejemplo *cabeza;
    Ejemplo *cola;
    int n;
} Lista;

/* ---------------------------- FUNCIONES ---------------------------- */

const char *nombre_num(int i);          /* nombre de la columna numerica i      */
const char *nombre_cat(int i);          /* nombre de la columna categorica i    */
char letra_clase(int c);                /* 'G', 'E' o 'P'                       */
int clase_de_letra(char letra);         /* -1 si no es G, E o P                 */
const char *nombre_nivel(int v);        /* "grande", "medio" o "peque"          */
int nivel_de_nombre(const char *s);     /* -1 si no se reconoce                 */

Ejemplo *ejemplo_crear(void);                           /* NULL si no hay memoria */
Ejemplo *lista_insertar_copia(Lista *l, const Ejemplo *e);
int lista_copiar(const Lista *origen, Lista *destino);  /* 1 si todo bien, 0 si no */
int lista_indice(const Lista *l, const Ejemplo *e);     /* -1 si no esta          */
Ejemplo *lista_nodo(const Lista *l, int indice);        /* NULL si no existe      */
int lista_eliminar_marcados(Lista *l, int por_clase[NUM_CLASES]); /* devuelve cuantos */

/* ----------------------------- ACCIONES ---------------------------- */

void lista_iniciar(Lista *l);
void lista_insertar(Lista *l, Ejemplo *e);              /* al final, O(1) */
void lista_liberar(Lista *l);
void lista_contar_clases(const Lista *l, int cuenta[NUM_CLASES]);
void ejemplo_imprimir(const Ejemplo *e, int normalizado);

#endif
