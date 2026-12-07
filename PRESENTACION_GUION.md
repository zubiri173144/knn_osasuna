# Guion de la presentacion (todos los miembros participan por igual)

Duracion orientativa: 12-15 min. Reparto sugerido: A = 1-3, B = 4-6, C = 7-9.
Las cifras entre `[ ]` se rellenan con la salida de `./knn todo datos/dataset_osasuna.csv`.

1. **El problema y por que es interesante** – prediccion G/E/P de Osasuna; sentido practico.
2. **Datos** – fuente, atributos (6 numericos + 2 categoricos), clase, [n ejemplos, reparto G/E/P]. Evitar fugas: solo informacion previa al partido.
3. **Flujo sin fuga de informacion** – particion 80/20 estratificada con semilla; min-max solo con train; ENN solo en train; K por leave-one-out; prueba una sola vez.
4. **Decisiones de diseno** – lista enlazada (costes), distancia mixta, desempate, valores ausentes, atributo constante (tabla del README).
5. **K-NN: resultados** – K=1 y K elegido [K, exactitud]; matriz de confusion; sensibilidad por clase; comparacion con la linea base (clase mayoritaria [x]).
6. **Normalizacion y outliers** – con/sin normalizar; `descanso` y la normalizacion recortada p5-p95 (`analisis`).
7. **ENN** – [ejemplos antes/despues], que clases pierde, efecto en la prueba. Aviso critico: la cifra leave-one-out con ENN esta inflada (ejemplo 0.8477 -> 0.9934 del enunciado); vale la de la prueba.
8. **Evolucion segun tamano y K** – grafica `salida_evolucion.png`; por que sube/se estabiliza; tiempos y cuello de botella O(N²·n).
9. **Alternativas y conclusiones** – votos ponderados, otra normalizacion, pesos por atributo, ENN repetido, estructuras de busqueda; limites del problema (el futbol tiene mucho azar).

Preguntas probables del profesor: por que lista enlazada y no vector; por que
desempate por vecino mas proximo; por que el empate se predice mal; que
significa que K-NN supere (o no) la linea base.
