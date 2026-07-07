#ifndef ANIM_H
#define ANIM_H


typedef enum {
    ANIM_IDLE  = 0,
    ANIM_WALK,
    ANIM_JUMP,
    ANIM_COUNT
} AnimEstado;

typedef struct {
    AnimEstado estado;
    int quadro;
    float timer;
    int espelhar;
    int finalizado;
} AnimPlayer;


void animInit(void);
void animSetup(AnimPlayer* anim);


void animUpdate(AnimPlayer* anim,
                float dt,
                float velX,
                float velY,
                int   noChao,
                int   direcao);


void animDraw(const AnimPlayer* anim,
              float posX, float posY,
              float largura, float altura);


int animCarregada(void);

#endif 
