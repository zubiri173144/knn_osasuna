#!/bin/sh
# Ejecuta todos los modos con un dataset SINTETICO (aleatorio, no real) para
# comprobar que el programa compila y funciona. Los resultados no significan nada.
set -e
cd "$(dirname "$0")/.."
make knn
for modo in datos uno1 conjunto1 unok conjuntok enn evolucion analisis; do
    echo "---- modo $modo ----"
    ./knn $modo pruebas/sintetico_NO_REAL.csv > /dev/null
    echo "ok"
done
rm -f salida_evolucion.csv
echo "Todos los modos se ejecutan correctamente."
