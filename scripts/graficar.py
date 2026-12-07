#!/usr/bin/env python3
"""Dibuja la evolucion de la exactitud (Parte 9) a partir de salida_evolucion.csv.

Uso:  python3 scripts/graficar.py [salida_evolucion.csv] [grafica_evolucion.png]

Solo sirve para dibujar; todo el calculo lo hace el programa en C.
Necesita matplotlib (pip install matplotlib).
"""
import csv
import sys
from collections import defaultdict

try:
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
except ImportError:
    sys.exit("Falta matplotlib: pip install matplotlib")

ruta = sys.argv[1] if len(sys.argv) > 1 else "salida_evolucion.csv"
salida = sys.argv[2] if len(sys.argv) > 2 else "salida_evolucion.png"

datos = {0: defaultdict(list), 1: defaultdict(list)}   # enn -> k -> [(tam, exactitud)]
with open(ruta, newline="") as f:
    for fila in csv.DictReader(f):
        datos[int(fila["enn"])][int(fila["k"])].append((int(fila["tam"]), float(fila["exactitud"])))

fig, ejes = plt.subplots(1, 2, figsize=(12, 4.5), sharey=True)
for enn, titulo in ((0, "Sin ENN"), (1, "Con ENN")):
    ax = ejes[enn]
    for k in sorted(datos[enn]):
        puntos = sorted(datos[enn][k])
        ax.plot([p[0] for p in puntos], [p[1] for p in puntos], marker="o", label=f"K={k}")
    ax.set_title(titulo)
    ax.set_xlabel("Ejemplos de entrenamiento (antes de ENN)")
    ax.grid(alpha=0.3)
ejes[0].set_ylabel("Exactitud en prueba")
ejes[1].legend(ncol=2, fontsize=8)
fig.tight_layout()
fig.savefig(salida, dpi=150)
print("Grafica guardada en", salida)
