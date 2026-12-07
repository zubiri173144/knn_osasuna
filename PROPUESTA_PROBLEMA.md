# Propuesta de problema (para aprobacion del profesor)

**Equipo:** [Integrante 1], [Integrante 2], [Integrante 3]  
**Grupo de practicas:** [Tu grupo de practicas]  
**Repositorio GitHub:** [URL del repositorio del equipo]

## 1. Problema y por que es interesante
Predecir el resultado de un partido del Club Atletico Osasuna en Primera Division (LaLiga) como problema de clasificacion multiclase con tres categorias: **G** (victoria), **E** (empate) y **P** (derrota), utilizando exclusivamente informacion disponible **antes** de disputarse cada encuentro.

Es un problema real, cercano y con sentido practico: permite cuantificar cuanto influyen el factor campo (local/visitante), la entidad del rival, la clasificacion previa, la racha reciente de puntos y goles, y los dias de descanso en el rendimiento del equipo. Ademas, permite analizar con espiritu critico los limites de la prediccion en dominios con alto componente aleatorio como el futbol.

## 2. Origen del dataset
* **Fuente publica:** Portal historico de resultados futbolisticos *football-data.co.uk* (`https://www.football-data.co.uk/spainm.php`, ficheros `mmz4281/<temporada>/SP1.csv`, temporadas `2008-09` a `2025-26`).
* **Construccion:** Los ficheros originales contienen resultados partido a partido (`Date`, `HomeTeam`, `AwayTeam`, `FTHG`, `FTAG`). Mediante el programa propio en C `herramientas/construir_dataset.c` (ejecutado con `sh scripts/obtener_datos.sh`) se reconstruye la clasificacion jornada a jornada y se extraen los atributos previos de cada partido de Osasuna en Primera Division, generando `datos/dataset_osasuna.csv` sin fuga de informacion (*data leakage*).

## 3. Atributos y tipos (8 atributos + 3 de identificacion)
* **Atributos numericos (6):**
  1. `pos_osasuna`: puesto de Osasuna en la tabla antes del partido (1 a 20).
  2. `pos_rival`: puesto del rival en la tabla antes del partido (1 a 20).
  3. `pts_ult5`: puntos sumados por Osasuna en sus 5 partidos anteriores de esa temporada (0 a 15).
  4. `gf_ult5`: media de goles a favor de Osasuna en esos 5 partidos anteriores.
  5. `gc_ult5`: media de goles en contra de Osasuna en esos 5 partidos anteriores.
  6. `descanso`: dias transcurridos desde el anterior partido de liga de Osasuna.
* **Atributos categoricos (2):**
  1. `local`: `1` si Osasuna juega en El Sadar (local), `0` si juega como visitante.
  2. `nivel_rival`: categoria del rival segun su puesto final la temporada anterior (`grande`: 1-6, `medio`: 7-14, `peque`: 15-20 o recien ascendido).
* **Columnas de identificacion (no entran en el calculo de distancia):** `temporada`, `jornada`, `rival`.

## 4. Clase objetivo y reparto
* **Clase (`resultado`):** 3 clases (`G` = victoria, `E` = empate, `P` = derrota).
* **Reparto aproximado (~430 partidos tras descartar las 5 primeras jornadas de cada temporada):**
  * `G` (victoria): ~34 % *(confirmar cifra exacta al ejecutar `./knn datos datos/dataset_osasuna.csv`)*
  * `E` (empate): ~27 % *(confirmar cifra exacta)*
  * `P` (derrota): ~39 % *(confirmar cifra exacta)*

## 5. Tamano del dataset y viabilidad computacional
El dataset reune alrededor de **430 ejemplos** (entre 420 y 450 segun los partidos disputados de la temporada en curso). Se situa dentro del rango recomendado (entre unos cientos y unos pocos miles de ejemplos): es suficientemente amplio para obtener particiones entrenamiento/prueba (80 % / 20 %) significativas y permite ejecutar tanto K-NN como el preprocesamiento de Wilson (ENN, de coste cuadratico $O(N^2 \cdot n)$) en milisegundos.

## 6. Que errores serian mas graves y como se evaluaran
* **Gravedad de los errores:** En un contexto de analisis deportivo o planificacion de partido, confundir una victoria con una derrota (predecir `G` cuando ocurre `P`, o viceversa) es el error mas grave, ya que supone errar completamente el signo del encuentro. Confundir un empate (`E`) con una victoria o derrota ajustada es un error de menor severidad, pero muy frecuente por la propia naturaleza del futbol.
* **Metricas:** No nos limitaremos a la exactitud global (*accuracy*), comparandola siempre con la linea base de predecir la clase mayoritaria; analizaremos la **matriz de confusion 3x3**, la **precision**, la **sensibilidad** (*recall*) por clase y el **F1-macro**.
