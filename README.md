# K-NN y algoritmo de Wilson (ENN) aplicados a partidos de Osasuna

Trabajo de Algoritmia (UPNA, curso 2026-2027). Se predice el resultado de un
partido de Osasuna en LaLiga (G victoria, E empate, P derrota) con K-NN y se
estudia el efecto del preprocesamiento de Wilson (ENN), usando solo informacion
disponible antes del partido. Todo en C, sin librerias de ciencia de datos.

## Estructura

```
src/                  codigo del programa (un modulo .c/.h por responsabilidad)
  ejemplo.[ch]          tipos y lista enlazada dinamica         (Parte 3)
  lectura.[ch]          lectura del CSV                         (Parte 1)
  normalizar.[ch]       min-max con min y max del train         (Parte 2)
  particion.[ch]        particion 80/20 estratificada, semilla  (flujo 3.6)
  knn.[ch]              distancia mixta, vecinos, votacion      (Partes 4 y 6)
  evaluacion.[ch]       matriz de confusion, eleccion de K      (Partes 5 y 7)
  enn.[ch]              algoritmo de Wilson en dos fases        (Parte 8)
  experimentos.[ch]     evolucion y analisis critico            (Parte 9)
  main.c                modos de ejecucion
herramientas/construir_dataset.c   construye el CSV a partir de football-data.co.uk
scripts/obtener_datos.sh           descarga los datos y construye el dataset
scripts/graficar.py                dibuja la grafica de la Parte 9 (opcional)
scripts/generar_entregables.sh     ejecuta todo y guarda resultados en resultados/
resultados/                        carpeta para guardar informe, CSV y grafica finales
pruebas/                           prueba rapida con datos sinteticos (no reales)
datos/                             aqui van los CSV (dataset_osasuna.csv)
Makefile
DICCIONARIO_DATOS.md               descripcion de cada columna del CSV
PROPUESTA_PROBLEMA.md              propuesta para aprobar por el profesor
PRESENTACION_GUION.md              guion y reparto de la presentacion
```

## Compilar y ejecutar

```
make                                  # compila knn y construir_dataset sin avisos
sh scripts/obtener_datos.sh           # descarga LaLiga y crea datos/dataset_osasuna.csv
./knn todo datos/dataset_osasuna.csv  # ejecuta todas las partes y el analisis
python3 scripts/graficar.py           # (opcional) dibuja salida_evolucion.png
make prueba                           # comprobacion rapida con datos sinteticos
```

Requisitos: `gcc`, `make`, `curl` o `wget` (solo para descargar los datos) y, opcionalmente,
Python 3 con `matplotlib` (solo para la grafica). Si no hay internet, `scripts/obtener_datos.sh`
indica que ficheros descargar a mano y vuelve a usarlos al repetirlo.

Uso: `./knn <modo> <dataset.csv> [K] [semilla] [indice]` (semilla por defecto 42).

| Modo        | Parte | Que hace |
|-------------|-------|----------|
| `datos`     | 1-3   | Lee el CSV, informa de ejemplos/atributos/clases, divide 80/20, muestra la escala y ejemplos normalizados |
| `uno1`      | 4     | Clasifica un ejemplo de prueba (`indice`) con K=1: vecino mas proximo, distancia minima, prediccion, acierto |
| `conjunto1` | 5     | K=1 sobre un conjunto: leave-one-out en train y evaluacion en prueba, con matriz de confusion |
| `unok`      | 6     | Un ejemplo con K=k (por defecto 5): lista los K vecinos, vota y desempata |
| `conjuntok` | 7     | Elige K por leave-one-out en train y evalua una sola vez en prueba |
| `enn`       | 8     | ENN (K por defecto 3): ejemplos antes/despues, por clase, y efecto en la prueba |
| `evolucion` | 9     | Tabla de exactitud segun tamano del train (10-100 %) y K, sin y con ENN; escribe `salida_evolucion.csv` |
| `analisis`  | 5.3   | Normalizacion, desempates, votos ponderados, variantes de ENN, tiempos, linea base |
| `todo`      | todas | Todo lo anterior |

## Flujo de trabajo (sin fugas de informacion)

1. Dividir en train (80 %) y prueba (20 %): aleatorio, semilla fija, estratificado por clase.
2. Calcular min y max **solo con el train** y normalizar; la prueba se normaliza con esos mismos valores.
3. ENN **solo sobre el train**. La prueba nunca se limpia.
4. Elegir K con leave-one-out sobre el train (en caso de empate, el K menor).
5. Evaluar **una vez** en la prueba, con matriz de confusion y no solo exactitud.

## Decisiones de diseno (para justificar en la presentacion)

| Decision | Eleccion | Motivo |
|---|---|---|
| Estructura de datos | Lista enlazada con puntero a la cola | Insertar O(1), recorrer O(N), borrar un nodo durante el recorrido O(1): ENN elimina muchos ejemplos y con un vector cada borrado costaria O(N). K-NN y ENN solo recorren, no necesitan acceso aleatorio |
| Distancia | Euclidea sobre numericos normalizados + 0/1 en categoricos (`local`, `nivel_rival`) | Es la del enunciado |
| Voraz | Se mantiene un vector ordenado con los K mejores y se sustituye el peor al ver uno mas cercano | Coste O(N·n + N·K) por ejemplo |
| Desempate | Gana la clase cuyo vecino mas proximo esta mas cerca (alternativa implementada: distancia media) | Con 3 clases hay empates incluso con K impar; `analisis` compara ambas |
| Valores ausentes | Se descarta el ejemplo y se cuenta | El dataset lo genera nuestro programa: un ausente indica un error que hay que ver |
| Atributo constante | Se normaliza a 0 | Evita dividir entre cero |
| Outliers | Normalizacion min-max recortada (percentiles 5-95) como alternativa | `descanso` tiene valores extremos (p. ej. el paron de 2019-20); `analisis` la compara |
| Aleatoriedad | Generador xorshift32 propio | Misma particion en cualquier ordenador, sin estado global |
| K maximo a probar | 40 | Suficiente para ver el efecto de K grande sin alargar el calculo |

## Que mirar al interpretar los resultados

* **Linea base:** `analisis` y `conjuntok` imprimen la exactitud de predecir siempre la clase mayoritaria. Un modelo que no la supere no ha aprendido nada util.
* **Con ENN, la cifra leave-one-out sale muy alta** (puede acercarse a 1): ENN elimina justo los ejemplos que K-NN clasifica mal y despues se mide sobre el mismo conjunto limpio. Esa cifra no vale como resultado; la que cuenta es la de la prueba, que no se limpia.
* Mirar la **sensibilidad por clase**: lo esperable es que el empate (E) sea la clase mas dificil.
* La **Parte 9** usa la prueba para dibujar curvas, no para elegir ningun parametro.

## Datos

* Descripcion completa de columnas: `DICCIONARIO_DATOS.md`.
* Fuente: football-data.co.uk (`mmz4281/<temporada>/SP1.csv`). Columnas usadas: `Date`, `HomeTeam`, `AwayTeam`, `FTHG`, `FTAG`.
* Cada fila es un partido de Osasuna; todos los atributos se calculan con partidos **anteriores** (los 5 anteriores de la misma temporada para la forma reciente, y la tabla antes de la fecha del partido). Descripcion de columnas en `DICCIONARIO_DATOS.md`.
* Se descartan los 5 primeros partidos de cada temporada y la primera temporada solo sirve de referencia para el nivel del rival.
* `rival_europa` no se puede obtener de estos datos y no se incluye.
* El dataset original no se modifica: la normalizacion se hace en memoria y los resultados se escriben aparte (`salida_*`, ignorados por git).

## Trabajo en equipo (Git)

Un responsable por modulo para evitar conflictos; acordad primero los `.h`, haced `pull` antes de editar y `push` cada 20-30 minutos. Ver Anexo A del enunciado.

## Lista de entrega (antes del domingo previo a la ultima semana de practicas)

- [ ] Problema aprobado por el profesor (`PROPUESTA_PROBLEMA.md`)
- [ ] `sh scripts/obtener_datos.sh` ejecutado y `datos/dataset_osasuna.csv` incluido en el repositorio
- [ ] `make` sin avisos y `./knn todo datos/dataset_osasuna.csv` ejecutado; resultados guardados
- [ ] Grafica y resultados guardados (`sh scripts/generar_entregables.sh` -> genera `resultados/informe_completo.txt`, `resultados/evolucion.csv` y `resultados/grafica_evolucion.png`)
- [ ] Soporte de la presentacion (siguiendo `PRESENTACION_GUION.md`)
- [ ] Repositorio en GitHub con commits de los tres miembros (`git init`, `git remote add origin ...`, `git push`)

Nota: `.gitignore` excluye `salida_*.csv` y `salida_*.png`; si queréis entregar
la grafica y la tabla de la Parte 9, copiadlas con otro nombre (p. ej. `resultados/`).
