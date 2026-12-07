#!/bin/sh
# Compila, descarga datos (si no existen), ejecuta todas las partes,
# genera la grafica y guarda los resultados en resultados/ para la entrega.
set -e
cd "$(dirname "$0")/.."

make
if [ ! -s datos/dataset_osasuna.csv ]; then
    sh scripts/obtener_datos.sh
fi

./knn todo datos/dataset_osasuna.csv | tee resultados/informe_completo.txt
cp salida_evolucion.csv resultados/evolucion.csv

if python3 -c "import matplotlib" >/dev/null 2>&1; then
    python3 scripts/graficar.py resultados/evolucion.csv resultados/grafica_evolucion.png
else
    echo "Aviso: matplotlib no instalado; instala con 'pip install matplotlib' para generar resultados/grafica_evolucion.png"
fi

echo
echo "Entregables generados en resultados/:"
ls -lh resultados/
