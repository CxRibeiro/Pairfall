#ifndef MENUS_H
#define MENUS_H

#include <stdbool.h>

void iniciarNovoJogo(const char* event);
void abrirPastaCapturas(void);
void voltarAoMenuPrincipal(void);

void desenharTelaMenu(void);
void desenharSobreposicaoPause(void);
void desenharTelaVitoria(void);
void desenharTelaGameOver(void);

void menuLimparEstadoPause(void);
bool menuProcessarTecla(unsigned char k);

void moverMouse(int x, int y);
void cliqueMouse(int button, int state, int x, int y);

#endif
