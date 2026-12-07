/*
 * construir_dataset.c
 *
 * Construye dataset_osasuna.csv a partir de los CSV de resultados de LaLiga de
 * football-data.co.uk (un archivo por temporada). Solo usa la biblioteca
 * estandar de C. Estructura: tipos, funciones (devuelven un valor) y acciones
 * (void, no devuelven nada). No usa funciones static ni variables globales.
 *
 * COMPILAR
 *     gcc -Wall -Wextra -o construir_dataset construir_dataset.c
 *
 * EJECUTAR (archivos en orden cronologico, nombre SP1_<temporada>.csv)
 *     ./construir_dataset dataset_osasuna.csv datos/SP1_2019-20.csv datos/SP1_2020-21.csv ...
 *
 * Columnas que se leen del original: Date, HomeTeam, AwayTeam, FTHG, FTAG.
 *
 * DECISIONES (justificarlas en la presentacion)
 *   - La primera temporada solo sirve de referencia para el nivel del rival en
 *     la siguiente. No genera filas.
 *   - Se descartan los 5 primeros partidos de cada temporada (no hay 5 partidos
 *     previos de esa temporada para calcular la forma reciente).
 *   - Posiciones: puntos, luego diferencia de goles, luego goles a favor.
 *     LaLiga desempata por enfrentamiento directo, asi que alguna posicion
 *     puede diferir de la oficial.
 *   - La tabla antes de un partido incluye solo partidos con fecha anterior a
 *     la de ese partido.
 *   - jornada = numero de partido de Osasuna en la temporada.
 *   - descanso = dias desde el anterior partido de liga de Osasuna.
 *   - nivel_rival segun el puesto final del rival la temporada anterior:
 *     grande 1-6, medio 7-14, peque 15-20 o recien ascendido.
 *   - rival_europa no se puede obtener de estos datos, por eso no se incluye.
 *   - Si en una temporada Osasuna no juega en Primera (no aparece en el
 *     archivo), esa temporada no genera filas pero sigue sirviendo de
 *     referencia para el nivel de los rivales de la siguiente. (Modificacion
 *     respecto a la primera version: antes se perdia la referencia y la
 *     temporada siguiente salia con todos los rivales como "peque".)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define EQUIPO "Osasuna"
#define MAX_PARTIDOS 600
#define MAX_EQUIPOS 40
#define MAX_NOMBRE 40
#define MAX_HIST 80
#define MAX_LINEA 8192
#define MAX_CAMPOS 256
#define PARTIDOS_PREVIOS 5
#define SIN_FECHA -999999

/* ---------------------------- TIPOS ---------------------------- */

typedef struct {
    int dia;                    /* dias desde 1970-01-01 */
    char local[MAX_NOMBRE];
    char visitante[MAX_NOMBRE];
    int gl;                     /* goles del local */
    int gv;                     /* goles del visitante */
} Partido;

typedef struct {
    char nombre[MAX_NOMBRE];
    int pts;
    int gf;
    int gc;
} Equipo;

typedef struct {
    char nombre[MAX_NOMBRE];
    int pos;
} PosFinal;

typedef struct {
    int dia;
    int gf;
    int gc;
    int pts;
} Historial;

/* --------------------------- FUNCIONES -------------------------- */

/* Dias desde 1970-01-01 para una fecha del calendario gregoriano. */
int dias_civil(int y, int m, int d)
{
    int era, yoe, doy, doe;
    if (m <= 2) {
        y -= 1;
    }
    era = (y >= 0 ? y : y - 399) / 400;
    yoe = y - era * 400;
    doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

/* Acepta dd/mm/yyyy, dd/mm/yy y yyyy-mm-dd. Devuelve SIN_FECHA si no entiende. */
int parse_fecha(const char *s)
{
    int a, b, c;
    if (sscanf(s, "%d-%d-%d", &a, &b, &c) == 3 && a > 31) {
        return dias_civil(a, b, c);
    }
    if (sscanf(s, "%d/%d/%d", &a, &b, &c) == 3) {
        if (c < 100) {
            c += (c < 70) ? 2000 : 1900;
        }
        return dias_civil(c, b, a);
    }
    return SIN_FECHA;
}

/* Trocea una linea por comas (en el sitio). Devuelve el numero de campos. */
int dividir(char *linea, char *campos[], int max)
{
    int n = 0;
    char *p = linea;
    size_t len = strlen(linea);
    while (len > 0 && (linea[len - 1] == '\n' || linea[len - 1] == '\r')) {
        linea[--len] = '\0';
    }
    campos[n++] = p;
    while (*p != '\0' && n < max) {
        if (*p == ',') {
            *p = '\0';
            campos[n++] = p + 1;
        }
        p++;
    }
    return n;
}

int es_entero(const char *s)
{
    return s[0] != '\0' && isdigit((unsigned char)s[0]);
}

/* 1 si el equipo a va antes que el b en la tabla, 0 si no. */
int precede(const Equipo *a, const Equipo *b)
{
    int da = a->gf - a->gc;
    int db = b->gf - b->gc;
    if (a->pts != b->pts) return a->pts > b->pts;
    if (da != db) return da > db;
    if (a->gf != b->gf) return a->gf > b->gf;
    return strcmp(a->nombre, b->nombre) < 0;
}

/* Posicion del equipo en el vector, o -1 si no esta. */
int buscar_equipo(const Equipo *eq, int ne, const char *nombre)
{
    int i;
    for (i = 0; i < ne; i++) {
        if (strcmp(eq[i].nombre, nombre) == 0) {
            return i;
        }
    }
    return -1;
}

/* "grande", "medio" o "peque" segun el puesto final del rival la temporada anterior. */
const char *nivel_rival(const PosFinal *prev, int nprev, const char *rival)
{
    int i;
    for (i = 0; i < nprev; i++) {
        if (strcmp(prev[i].nombre, rival) == 0) {
            if (prev[i].pos <= 6) return "grande";
            if (prev[i].pos <= 14) return "medio";
            return "peque";
        }
    }
    return "peque"; /* recien ascendido */
}

/* ---------------------------- ACCIONES -------------------------- */

/* Ordena los partidos por fecha (insercion, estable). */
void ordenar_partidos(Partido *p, int n)
{
    int i, j;
    Partido aux;
    for (i = 1; i < n; i++) {
        aux = p[i];
        j = i - 1;
        while (j >= 0 && p[j].dia > aux.dia) {
            p[j + 1] = p[j];
            j--;
        }
        p[j + 1] = aux;
    }
}

/* pos[i] = posicion (1..ne) del equipo i en la tabla actual. */
void calcular_posiciones(const Equipo *eq, int ne, int *pos)
{
    int idx[MAX_EQUIPOS];
    int i, j, aux;
    for (i = 0; i < ne; i++) {
        idx[i] = i;
    }
    for (i = 1; i < ne; i++) {
        aux = idx[i];
        j = i - 1;
        while (j >= 0 && precede(&eq[aux], &eq[idx[j]])) {
            idx[j + 1] = idx[j];
            j--;
        }
        idx[j + 1] = aux;
    }
    for (i = 0; i < ne; i++) {
        pos[idx[i]] = i + 1;
    }
}

/* Suma un partido a la tabla (puntos, goles a favor y en contra). */
void aplicar_partido(Equipo *eq, int il, int iv, int gl, int gv)
{
    eq[il].gf += gl;
    eq[il].gc += gv;
    eq[iv].gf += gv;
    eq[iv].gc += gl;
    if (gl > gv) {
        eq[il].pts += 3;
    } else if (gl < gv) {
        eq[iv].pts += 3;
    } else {
        eq[il].pts += 1;
        eq[iv].pts += 1;
    }
}

/* Copia el nombre cambiando los espacios por guiones bajos. */
void nombre_limpio(const char *origen, char *destino, size_t tam)
{
    size_t i;
    for (i = 0; i + 1 < tam && origen[i] != '\0'; i++) {
        destino[i] = isspace((unsigned char)origen[i]) ? '_' : origen[i];
    }
    destino[i] = '\0';
}

/* "datos/SP1_2020-21.csv" -> "2020-21" */
void etiqueta_de(const char *ruta, char *etiqueta, size_t tam)
{
    const char *p = strstr(ruta, "SP1_");
    if (p != NULL && strlen(p) >= 4 + 7) {
        snprintf(etiqueta, tam, "%.7s", p + 4);
    } else {
        snprintf(etiqueta, tam, "%.15s", ruta);
    }
}

/* Anade a eq los equipos que aparecen en los partidos de la temporada. */
void cargar_equipos(const Partido *p, int n, Equipo *eq, int *ne)
{
    int i, k;
    const char *nombres[2];
    *ne = 0;
    for (i = 0; i < n; i++) {
        nombres[0] = p[i].local;
        nombres[1] = p[i].visitante;
        for (k = 0; k < 2; k++) {
            if (buscar_equipo(eq, *ne, nombres[k]) < 0 && *ne < MAX_EQUIPOS) {
                strncpy(eq[*ne].nombre, nombres[k], MAX_NOMBRE - 1);
                eq[*ne].nombre[MAX_NOMBRE - 1] = '\0';
                eq[*ne].pts = 0;
                eq[*ne].gf = 0;
                eq[*ne].gc = 0;
                (*ne)++;
            }
        }
    }
}

/*
 * Lee una temporada y deja los partidos ordenados por fecha.
 * Devuelve el numero de partidos leidos, o -1 si no se puede abrir el archivo.
 */
int leer_temporada(const char *ruta, Partido *p, int max)
{
    char linea[MAX_LINEA];
    char *campos[MAX_CAMPOS];
    int i_fecha = -1, i_local = -1, i_visit = -1, i_gl = -1, i_gv = -1;
    int n = 0, nc, k, maxidx;
    FILE *f = fopen(ruta, "r");

    if (f == NULL) {
        return -1;
    }
    if (fgets(linea, sizeof(linea), f) == NULL) {
        fclose(f);
        return 0;
    }
    if ((unsigned char)linea[0] == 0xEF && (unsigned char)linea[1] == 0xBB &&
        (unsigned char)linea[2] == 0xBF) {
        memmove(linea, linea + 3, strlen(linea + 3) + 1); /* quitar BOM */
    }
    nc = dividir(linea, campos, MAX_CAMPOS);
    for (k = 0; k < nc; k++) {
        if (strcmp(campos[k], "Date") == 0) i_fecha = k;
        else if (strcmp(campos[k], "HomeTeam") == 0) i_local = k;
        else if (strcmp(campos[k], "AwayTeam") == 0) i_visit = k;
        else if (strcmp(campos[k], "FTHG") == 0) i_gl = k;
        else if (strcmp(campos[k], "FTAG") == 0) i_gv = k;
    }
    if (i_fecha < 0 || i_local < 0 || i_visit < 0 || i_gl < 0 || i_gv < 0) {
        fprintf(stderr, "Aviso: faltan columnas en %s\n", ruta);
        fclose(f);
        return 0;
    }
    maxidx = i_fecha;
    if (i_local > maxidx) maxidx = i_local;
    if (i_visit > maxidx) maxidx = i_visit;
    if (i_gl > maxidx) maxidx = i_gl;
    if (i_gv > maxidx) maxidx = i_gv;

    while (n < max && fgets(linea, sizeof(linea), f) != NULL) {
        int dia;
        nc = dividir(linea, campos, MAX_CAMPOS);
        if (nc <= maxidx) {
            continue; /* fila corta o vacia */
        }
        if (!es_entero(campos[i_gl]) || !es_entero(campos[i_gv])) {
            continue; /* partido sin resultado */
        }
        dia = parse_fecha(campos[i_fecha]);
        if (dia == SIN_FECHA || campos[i_local][0] == '\0' || campos[i_visit][0] == '\0') {
            continue;
        }
        p[n].dia = dia;
        strncpy(p[n].local, campos[i_local], MAX_NOMBRE - 1);
        p[n].local[MAX_NOMBRE - 1] = '\0';
        strncpy(p[n].visitante, campos[i_visit], MAX_NOMBRE - 1);
        p[n].visitante[MAX_NOMBRE - 1] = '\0';
        p[n].gl = atoi(campos[i_gl]);
        p[n].gv = atoi(campos[i_gv]);
        n++;
    }
    fclose(f);
    ordenar_partidos(p, n);
    return n;
}

/*
 * Procesa una temporada. Si emitir != 0 escribe las filas en out y suma las
 * clases en conteo[0..2] (G, E, P). Rellena finales con la tabla final.
 * Devuelve el numero de filas escritas, o -1 si Osasuna no juega esa temporada.
 */
int procesar_temporada(const char *etiqueta, const Partido *p, int n,
                       const PosFinal *prev, int nprev,
                       PosFinal *finales, int *nfinales,
                       FILE *out, int emitir, int *conteo)
{
    Equipo eq[MAX_EQUIPOS];
    int pos[MAX_EQUIPOS];
    Historial hist[MAX_HIST];
    int ne, nh = 0, filas = 0;
    int i, j, k, il, iv, i_osa;

    cargar_equipos(p, n, eq, &ne);
    i_osa = buscar_equipo(eq, ne, EQUIPO);
    /* Si Osasuna no juega esta temporada (i_osa < 0) no se emite ninguna fila,
     * pero se calcula igualmente la tabla final: sirve de referencia para el
     * nivel de los rivales la temporada siguiente. */

    i = 0;
    while (i < n) {
        int fin = i;
        while (fin < n && p[fin].dia == p[i].dia) {
            fin++;
        }
        calcular_posiciones(eq, ne, pos); /* tabla con partidos de fechas anteriores */

        for (j = i; j < fin; j++) {
            int es_local, gf, gc, pts, irival, pts5, gf5, gc5;
            char clase, rival[MAX_NOMBRE];
            if (strcmp(p[j].local, EQUIPO) != 0 && strcmp(p[j].visitante, EQUIPO) != 0) {
                continue;
            }
            es_local = strcmp(p[j].local, EQUIPO) == 0;
            gf = es_local ? p[j].gl : p[j].gv;
            gc = es_local ? p[j].gv : p[j].gl;
            pts = (gf > gc) ? 3 : (gf == gc ? 1 : 0);
            clase = (gf > gc) ? 'G' : (gf == gc ? 'E' : 'P');
            irival = buscar_equipo(eq, ne, es_local ? p[j].visitante : p[j].local);

            if (emitir && nh >= PARTIDOS_PREVIOS && irival >= 0) {
                pts5 = 0;
                gf5 = 0;
                gc5 = 0;
                for (k = nh - PARTIDOS_PREVIOS; k < nh; k++) {
                    pts5 += hist[k].pts;
                    gf5 += hist[k].gf;
                    gc5 += hist[k].gc;
                }
                nombre_limpio(eq[irival].nombre, rival, sizeof(rival));
                fprintf(out, "%s,%d,%s,%d,%s,%d,%d,%d,%.2f,%.2f,%d,%c\n",
                        etiqueta, nh + 1, rival, es_local,
                        nivel_rival(prev, nprev, eq[irival].nombre),
                        pos[i_osa], pos[irival], pts5,
                        (double)gf5 / PARTIDOS_PREVIOS,
                        (double)gc5 / PARTIDOS_PREVIOS,
                        p[j].dia - hist[nh - 1].dia, clase);
                filas++;
                conteo[clase == 'G' ? 0 : (clase == 'E' ? 1 : 2)]++;
            }
            if (nh < MAX_HIST) {
                hist[nh].dia = p[j].dia;
                hist[nh].gf = gf;
                hist[nh].gc = gc;
                hist[nh].pts = pts;
                nh++;
            }
        }

        for (j = i; j < fin; j++) {
            il = buscar_equipo(eq, ne, p[j].local);
            iv = buscar_equipo(eq, ne, p[j].visitante);
            if (il >= 0 && iv >= 0) {
                aplicar_partido(eq, il, iv, p[j].gl, p[j].gv);
            }
        }
        i = fin;
    }

    calcular_posiciones(eq, ne, pos);
    for (i = 0; i < ne; i++) {
        snprintf(finales[i].nombre, MAX_NOMBRE, "%.*s", MAX_NOMBRE - 1, eq[i].nombre);
        finales[i].pos = pos[i];
    }
    *nfinales = ne;
    return filas;
}

int main(int argc, char **argv)
{
    Partido partidos[MAX_PARTIDOS];
    PosFinal prev[MAX_EQUIPOS], finales[MAX_EQUIPOS];
    int nprev = 0, nfinales = 0;
    int conteo[3] = {0, 0, 0};
    int total = 0, k, n, filas;
    char etiqueta[32];
    FILE *out;

    if (argc < 4) {
        printf("Uso: %s salida.csv SP1_<temporada>.csv SP1_<temporada>.csv ...\n", argv[0]);
        printf("Hacen falta al menos 2 temporadas, en orden cronologico.\n");
        return 1;
    }
    out = fopen(argv[1], "w");
    if (out == NULL) {
        fprintf(stderr, "No se puede escribir en %s\n", argv[1]);
        return 1;
    }
    fprintf(out, "temporada,jornada,rival,local,nivel_rival,pos_osasuna,pos_rival,"
                 "pts_ult5,gf_ult5,gc_ult5,descanso,resultado\n");

    for (k = 2; k < argc; k++) {
        etiqueta_de(argv[k], etiqueta, sizeof(etiqueta));
        n = leer_temporada(argv[k], partidos, MAX_PARTIDOS);
        if (n < 0) {
            fprintf(stderr, "No se puede abrir %s\n", argv[k]);
            fclose(out);
            return 1;
        }
        filas = procesar_temporada(etiqueta, partidos, n, prev, nprev,
                                   finales, &nfinales, out, k > 2, conteo);
        if (filas < 0) {
            fprintf(stderr, "Error al procesar %s\n", etiqueta);
            fclose(out);
            return 1;
        }
        if (k == 2) {
            printf("%s: solo referencia (sin filas).\n", etiqueta);
        } else if (filas == 0) {
            printf("%s: sin partidos de %s (solo referencia).\n", etiqueta, EQUIPO);
        } else {
            printf("%s: %d filas.\n", etiqueta, filas);
            total += filas;
        }
        memcpy(prev, finales, sizeof(PosFinal) * (size_t)nfinales);
        nprev = nfinales;
    }
    fclose(out);

    printf("\nTotal de ejemplos: %d\n", total);
    if (total > 0) {
        printf("  G: %d (%.1f%%)\n", conteo[0], 100.0 * conteo[0] / total);
        printf("  E: %d (%.1f%%)\n", conteo[1], 100.0 * conteo[1] / total);
        printf("  P: %d (%.1f%%)\n", conteo[2], 100.0 * conteo[2] / total);
    }
    printf("Escrito en %s\n", argv[1]);
    return 0;
}
