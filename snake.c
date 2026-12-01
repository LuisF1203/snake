#include "ripes_system.h"
#include <stdio.h>
#include <stdlib.h>

// colores
#define NEGRO  0x000000
#define ROJO   0xFF0000
#define VERDE  0x00FF00
#define AZUL   0x0000FF
#define BLANCO 0xFFFFFF

#define MAX 300

volatile unsigned int *led   = (unsigned int *) LED_MATRIX_0_BASE;
volatile unsigned int *up    = (unsigned int *) D_PAD_0_UP;
volatile unsigned int *down  = (unsigned int *) D_PAD_0_DOWN;
volatile unsigned int *left  = (unsigned int *) D_PAD_0_LEFT;
volatile unsigned int *right = (unsigned int *) D_PAD_0_RIGHT;
volatile unsigned int *sw    = (unsigned int *) SWITCHES_0_BASE;

int ancho = LED_MATRIX_0_WIDTH / 2;
int alto  = LED_MATRIX_0_HEIGHT / 2;

// el gusano, x y y de cada pedazo (el 0 es la cabeza)
int gx[MAX];
int gy[MAX];
int largo = 1;

// la manzana
int mx, my;

// letras FIN, 1 es prendido
int fin[7][17] = {
    {1,1,1,1,1, 0, 1,1,1,1,1, 0, 1,0,0,0,1},
    {1,0,0,0,0, 0, 0,0,1,0,0, 0, 1,1,0,0,1},
    {1,0,0,0,0, 0, 0,0,1,0,0, 0, 1,0,1,0,1},
    {1,1,1,1,0, 0, 0,0,1,0,0, 0, 1,0,0,1,1},
    {1,0,0,0,0, 0, 0,0,1,0,0, 0, 1,0,0,0,1},
    {1,0,0,0,0, 0, 0,0,1,0,0, 0, 1,0,0,0,1},
    {1,0,0,0,0, 0, 1,1,1,1,1, 0, 1,0,0,0,1}
};

// pinta un cuadro de 2x2 leds
void pintar(int x, int y, unsigned int color) {
    int px = x * 2;
    int py = y * 2;
    led[py * LED_MATRIX_0_WIDTH + px] = color;
    led[py * LED_MATRIX_0_WIDTH + px + 1] = color;
    led[(py + 1) * LED_MATRIX_0_WIDTH + px] = color;
    led[(py + 1) * LED_MATRIX_0_WIDTH + px + 1] = color;
}

// pone toda la pantalla de un color
void llenar(unsigned int color) {
    for (int i = 0; i < LED_MATRIX_0_WIDTH * LED_MATRIX_0_HEIGHT; i++) {
        led[i] = color;
    }
}

// regresa 1 si x,y esta en el gusano y 0 si no
int lamda(int x, int y) {
    for (int i = 0; i < largo; i++) {
        if (gx[i] == x && gy[i] == y) {
            return 1;
        }
    }
    return 0;
}

// pone la manzana donde no este el gusano
void nueva_manzana() {
    mx = rand() % ancho;
    my = rand() % alto;
    while (lamda(mx, my) == 1) {
        mx = rand() % ancho;
        my = rand() % alto;
    }
    pintar(mx, my, ROJO);
}

// pantalla azul con FIN en blanco
void perder() {
    llenar(AZUL);

    int inicioX = (LED_MATRIX_0_WIDTH - 34) / 2;
    int inicioY = (LED_MATRIX_0_HEIGHT - 14) / 2;

    for (int f = 0; f < 7; f++) {
        for (int c = 0; c < 17; c++) {
            if (fin[f][c] == 1) {
                int x = inicioX + c * 2;
                int y = inicioY + f * 2;
                led[y * LED_MATRIX_0_WIDTH + x] = BLANCO;
                led[y * LED_MATRIX_0_WIDTH + x + 1] = BLANCO;
                led[(y + 1) * LED_MATRIX_0_WIDTH + x] = BLANCO;
                led[(y + 1) * LED_MATRIX_0_WIDTH + x + 1] = BLANCO;
            }
        }
    }
}

int main(void) {
    int i;
    int dir;
    int vivo;
    int comio;

    while (1) {
        // empezar
        llenar(NEGRO);
        largo = 1;
        gx[0] = ancho / 2;
        gy[0] = alto / 2;
        pintar(gx[0], gy[0], VERDE);
        nueva_manzana();
        dir = 3; // 0 arriba, 1 abajo, 2 izquierda, 3 derecha
        vivo = 1;

        while (vivo == 1) {
            // esperar y leer botones
            for (i = 0; i < 40000; i++) {
                if (*up == 1 && dir != 1) dir = 0;
                if (*down == 1 && dir != 0) dir = 1;
                if (*left == 1 && dir != 3) dir = 2;
                if (*right == 1 && dir != 2) dir = 3;
            }

            // nueva posicion de la cabeza
            int nx = gx[0];
            int ny = gy[0];
            if (dir == 0) ny = ny - 1;
            if (dir == 1) ny = ny + 1;
            if (dir == 2) nx = nx - 1;
            if (dir == 3) nx = nx + 1;

            // pared
            if (nx < 0 || nx >= ancho || ny < 0 || ny >= alto) {
                vivo = 0;
            }

            // consigo mismo
            if (vivo == 1 && lamda(nx, ny) == 1) {
                vivo = 0;
            }

            if (vivo == 1) {
                // comio?
                if (nx == mx && ny == my) {
                    comio = 1;
                    if (largo < MAX) largo++;
                } else {
                    comio = 0;
                    pintar(gx[largo - 1], gy[largo - 1], NEGRO); // borrar la cola
                }

                // recorrer el cuerpo
                for (i = largo - 1; i > 0; i--) {
                    gx[i] = gx[i - 1];
                    gy[i] = gy[i - 1];
                }
                gx[0] = nx;
                gy[0] = ny;
                pintar(nx, ny, VERDE);

                if (comio == 1) {
                    nueva_manzana();
                }
            }
        }

        perder();
        printf("Perdiste! Tamaño: %d\n", largo);
        printf("Prende el switch 0 para volver a jugar\n");

        while ((*sw & 1) == 1);
        while ((*sw & 1) == 0);
    }

    return 0;
}
