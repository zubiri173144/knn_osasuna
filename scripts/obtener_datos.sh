#!/bin/sh
# Descarga los CSV de LaLiga de football-data.co.uk y construye
# datos/dataset_osasuna.csv con herramientas/construir_dataset.c
#
# Uso (desde cualquier carpeta):   sh scripts/obtener_datos.sh
#
# Las temporadas van en orden cronologico. La primera solo sirve de referencia
# para el nivel de los rivales de la siguiente. Las temporadas en las que
# Osasuna estuvo en Segunda (2014-15, 2015-16, 2017-18, 2018-19) no generan filas
# pero se incluyen para que el nivel del rival se calcule bien despues.
# Con estas temporadas salen unos 430 partidos. Si quereis menos o mas,
# editad la lista.
set -e
cd "$(dirname "$0")/.."

TEMPORADAS="0809 0910 1011 1112 1213 1314 1415 1516 1617 1718 1819 1920 2021 2122 2223 2324 2425 2526"

descargar() {
    if command -v curl >/dev/null 2>&1; then
        curl -fsSL "$1" -o "$2" || { rm -f "$2"; return 1; }
    elif command -v wget >/dev/null 2>&1; then
        wget -q "$1" -O "$2" || { rm -f "$2"; return 1; }
    else
        echo "Error: hace falta curl o wget." >&2
        return 1
    fi
}

mkdir -p datos
ARCHIVOS=""
for t in $TEMPORADAS; do
    a=$(echo "$t" | cut -c1-2)
    b=$(echo "$t" | cut -c3-4)
    destino="datos/SP1_20${a}-${b}.csv"
    if [ ! -s "$destino" ]; then
        echo "Descargando temporada 20${a}-${b}..."
        if ! descargar "https://www.football-data.co.uk/mmz4281/${t}/SP1.csv" "$destino"; then
            echo "Error al descargar la temporada 20${a}-${b}." >&2
            echo "Sin internet? Descargad a mano https://www.football-data.co.uk/mmz4281/${t}/SP1.csv" >&2
            echo "y guardadlo como $destino; luego repetid este script (salta los ya descargados)." >&2
            exit 1
        fi
    fi
    ARCHIVOS="$ARCHIVOS $destino"
done

make construir_dataset
./construir_dataset datos/dataset_osasuna.csv $ARCHIVOS
echo
echo "Listo: datos/dataset_osasuna.csv"
echo "Ahora:  make && ./knn todo datos/dataset_osasuna.csv"
