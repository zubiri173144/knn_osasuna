CC = gcc
CFLAGS = -Wall -Wextra -pedantic -std=c99 -O2
SRC = $(wildcard src/*.c)
OBJ = $(SRC:.c=.o)
HDR = $(wildcard src/*.h)

all: knn construir_dataset

knn: $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJ) -lm

src/%.o: src/%.c $(HDR)
	$(CC) $(CFLAGS) -c $< -o $@

construir_dataset: herramientas/construir_dataset.c
	$(CC) -Wall -Wextra -O2 -o $@ $<

# Prueba rapida con datos sinteticos (NO reales): compila y ejecuta todos los modos
prueba: knn
	sh pruebas/prueba_rapida.sh

clean:
	rm -f src/*.o knn construir_dataset salida_*.csv salida_*.png

.PHONY: all prueba clean
