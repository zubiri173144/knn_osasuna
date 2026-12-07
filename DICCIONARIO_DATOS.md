# Diccionario de datos: `datos/dataset_osasuna.csv`

Cada fila es un partido de LaLiga de Osasuna. Todos los atributos se calculan
**solo con informacion anterior al partido** (sin fuga de informacion).
Fuente: football-data.co.uk (`SP1.csv` de cada temporada; columnas originales
usadas: `Date`, `HomeTeam`, `AwayTeam`, `FTHG`, `FTAG`). Generado por
`herramientas/construir_dataset.c`.

Formato: CSV con coma como separador y punto decimal.

| Columna | Tipo | Papel | Descripcion |
|---|---|---|---|
| `temporada` | texto (p. ej. `2019-20`) | identificacion | Temporada del partido. No participa en la distancia |
| `jornada` | entero | identificacion | Numero de partido de Osasuna esa temporada (se empieza en la 6) |
| `rival` | texto | identificacion | Equipo rival (nombre limpio). No participa en la distancia |
| `local` | categorico 0/1 | atributo | 1 si Osasuna juega en casa, 0 si juega fuera |
| `nivel_rival` | categorico `grande`/`medio`/`peque` | atributo | Segun el puesto **final del rival la temporada anterior**: grande = 1-6, medio = 7-14, peque = 15-20 o recien ascendido |
| `pos_osasuna` | numerico (entero) | atributo | Puesto de Osasuna en la tabla justo antes del partido (puntos, luego diferencia de goles, luego goles a favor) |
| `pos_rival` | numerico (entero) | atributo | Puesto del rival en la tabla justo antes del partido (mismo criterio) |
| `pts_ult5` | numerico (0-15) | atributo | Puntos de Osasuna en sus 5 partidos anteriores de la misma temporada |
| `gf_ult5` | numerico (decimal) | atributo | Media de goles a favor de Osasuna en esos 5 partidos |
| `gc_ult5` | numerico (decimal) | atributo | Media de goles en contra de Osasuna en esos 5 partidos |
| `descanso` | numerico (dias) | atributo | Dias desde el anterior partido de liga de Osasuna |
| `resultado` | clase `G`/`E`/`P` | **clase** | Resultado final para Osasuna: G = victoria, E = empate, P = derrota |

## Resumen para el programa C

* Atributos numericos (6, se normalizan con min-max del train): `pos_osasuna`,
  `pos_rival`, `pts_ult5`, `gf_ult5`, `gc_ult5`, `descanso`.
* Atributos categoricos (2, distancia 0/1): `local`, `nivel_rival`.
* Clase: `resultado` (3 clases).
* Solo identificacion (no entran en la distancia): `temporada`, `jornada`, `rival`.

## Notas y limitaciones

* Se descartan los 5 primeros partidos de cada temporada (no hay 5 previos).
* La primera temporada descargada solo sirve de referencia para `nivel_rival`.
* Las temporadas en las que Osasuna no jugo en Primera (2014-15, 2015-16,
  2017-18, 2018-19) no generan filas, pero se usan como referencia.
* Las posiciones pueden diferir de la tabla oficial en casos de desempate por
  enfrentamiento directo.
* `rival_europa` no se puede obtener de estos datos y no se incluye.
* `descanso` tiene valores extremos (p. ej. el parón por la COVID en 2019-20):
  es un outlier real que afecta a la normalizacion min-max.
