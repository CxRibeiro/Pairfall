
#include "anim.h"
#include <GL/glut.h>
#include <stdio.h>
#include <stdlib.h>
#include "stb_image.h"



#define CAMINHO_IDLE "assets/Images/frame parado.png"
#define CAMINHO_WALK_1 "assets/Images/Frame 1 andando.png"
#define CAMINHO_WALK_2 "assets/Images/Frame 2 andando.png"
#define CAMINHO_WALK_3 "assets/Images/Frame 3 andando.png"
#define CAMINHO_WALK_4 "assets/Images/Frame 4 andando.png"
#define CAMINHO_WALK_5 "assets/Images/Frame 5 andando.png"
#define CAMINHO_JUMP_RIGHT "assets/Images/pulando para direita.png"
#define CAMINHO_JUMP_LEFT "assets/Images/pulando para esquerda.png"
#define TOLERANCIA_FUNDO 12


typedef struct {
    unsigned int textura;
    int largura;
    int altura;
} Quadro;


typedef struct {
    Quadro *quadros; 
    int total;       
    float anim_spd;  
    int loop;        
} DefinicaoAnimacao;


static Quadro quadrosParado[1];
static Quadro quadrosAndando[5];
static Quadro quadrosPulo[2];


static DefinicaoAnimacao definicoes[ANIM_COUNT] = {
    { quadrosParado,   1,  1.0f, 1 },
    { quadrosAndando,  5, 10.0f, 1 },
    { quadrosPulo,     1,  1.0f, 1 },
};


static int g_animacaoCarregada = 0;


static void definirEstado(AnimPlayer* anim, AnimEstado novoEstado)
{
    if (anim->estado == novoEstado) return;
    anim->estado = novoEstado;
    anim->quadro = 0;
    anim->timer = 0.0f;
    anim->finalizado = 0;
}


static void liberarQuadro(Quadro* quadro)
{
    if (!quadro) return;
    if (quadro->textura) glDeleteTextures(1, &quadro->textura);
    quadro->textura = 0;
    quadro->largura = 0;
    quadro->altura = 0;
}

static void limparAnimacao(void)
{
    int i;
    for (i = 0; i < 1; i++) liberarQuadro(&quadrosParado[i]);
    for (i = 0; i < 5; i++) liberarQuadro(&quadrosAndando[i]);
    for (i = 0; i < 2; i++) liberarQuadro(&quadrosPulo[i]);
    g_animacaoCarregada = 0;
}


static int pixelEhFundo(const unsigned char* dados,
                        int idx,
                        unsigned char baseR,
                        unsigned char baseG,
                        unsigned char baseB)
{
    int dr = abs((int)dados[idx]     - (int)baseR);
    int dg = abs((int)dados[idx + 1] - (int)baseG);
    int db = abs((int)dados[idx + 2] - (int)baseB);

    return dr <= TOLERANCIA_FUNDO && dg <= TOLERANCIA_FUNDO && db <= TOLERANCIA_FUNDO;
}


static int imagemPossuiTransparencia(const unsigned char* dados, int pixels)
{
    int i;

    for (i = 0; i < pixels; i++) {
        if (dados[i * 4 + 3] < 255) return 1;
    }

    return 0;
}


static void removerFundoPelaBorda(unsigned char* dados,
                                  int w,
                                  int h,
                                  unsigned char baseR,
                                  unsigned char baseG,
                                  unsigned char baseB)
{
    int total = w * h;
    int* fila = (int*)malloc((size_t)total * sizeof(int));
    unsigned char* visitado = (unsigned char*)calloc((size_t)total, sizeof(unsigned char));
    int inicio = 0;
    int fim = 0;
    int x;
    int y;

    if (!fila || !visitado) {
        int i;
        for (i = 0; i < total; i++) {
            int idx = i * 4;
            if (pixelEhFundo(dados, idx, baseR, baseG, baseB)) dados[idx + 3] = 0;
        }
        free(fila);
        free(visitado);
        return;
    }

    for (x = 0; x < w; x++) {
        int topo = x;
        int base = (h - 1) * w + x;

        if (!visitado[topo] && pixelEhFundo(dados, topo * 4, baseR, baseG, baseB)) {
            visitado[topo] = 1;
            fila[fim++] = topo;
        }
        if (!visitado[base] && pixelEhFundo(dados, base * 4, baseR, baseG, baseB)) {
            visitado[base] = 1;
            fila[fim++] = base;
        }
    }

    for (y = 1; y < h - 1; y++) {
        int esquerda = y * w;
        int direita = y * w + (w - 1);

        if (!visitado[esquerda] && pixelEhFundo(dados, esquerda * 4, baseR, baseG, baseB)) {
            visitado[esquerda] = 1;
            fila[fim++] = esquerda;
        }
        if (!visitado[direita] && pixelEhFundo(dados, direita * 4, baseR, baseG, baseB)) {
            visitado[direita] = 1;
            fila[fim++] = direita;
        }
    }

    while (inicio < fim) {
        int atual = fila[inicio++];
        int px = atual % w;
        int py = atual / w;
        int vizinhos[4];
        int i;

        dados[atual * 4 + 3] = 0;

        vizinhos[0] = (px > 0)     ? atual - 1 : -1;
        vizinhos[1] = (px < w - 1) ? atual + 1 : -1;
        vizinhos[2] = (py > 0)     ? atual - w : -1;
        vizinhos[3] = (py < h - 1) ? atual + w : -1;

        for (i = 0; i < 4; i++) {
            int vizinho = vizinhos[i];
            if (vizinho < 0 || visitado[vizinho]) continue;
            if (!pixelEhFundo(dados, vizinho * 4, baseR, baseG, baseB)) continue;
            visitado[vizinho] = 1;
            fila[fim++] = vizinho;
        }
    }

    free(fila);
    free(visitado);
}


static int carregarQuadroComFundoTransparente(const char* caminho, Quadro* quadro)
{
    int w, h, ch;
    int pixels;
    unsigned char* dados;
    unsigned char baseR, baseG, baseB;
    int possuiTransparencia;

    if (!quadro) return 0;

    stbi_set_flip_vertically_on_load(1);
    dados = stbi_load(caminho, &w, &h, &ch, 4);
    if (!dados) {
        printf("[ANIM] Nao foi possivel carregar: %s\n", caminho);
        return 0;
    }

    baseR = dados[0];
    baseG = dados[1];
    baseB = dados[2];
    pixels = w * h;
    possuiTransparencia = imagemPossuiTransparencia(dados, pixels);
    if (!possuiTransparencia) {
        removerFundoPelaBorda(dados, w, h, baseR, baseG, baseB);
    }

    glGenTextures(1, &quadro->textura);
    glBindTexture(GL_TEXTURE_2D, quadro->textura);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, dados);

    quadro->largura = w;
    quadro->altura = h;
    stbi_image_free(dados);
    return 1;
}


void animSetup(AnimPlayer* anim)
{
    if (!anim) return;
    anim->estado = ANIM_IDLE;
    anim->quadro = 0;
    anim->timer = 0.0f;
    anim->espelhar = 0;
    anim->finalizado = 0;
}


void animInit(void)
{
    int ok = 1;

    limparAnimacao();

    ok &= carregarQuadroComFundoTransparente(CAMINHO_IDLE, &quadrosParado[0]);
    ok &= carregarQuadroComFundoTransparente(CAMINHO_WALK_1, &quadrosAndando[0]);
    ok &= carregarQuadroComFundoTransparente(CAMINHO_WALK_2, &quadrosAndando[1]);
    ok &= carregarQuadroComFundoTransparente(CAMINHO_WALK_3, &quadrosAndando[2]);
    ok &= carregarQuadroComFundoTransparente(CAMINHO_WALK_4, &quadrosAndando[3]);
    ok &= carregarQuadroComFundoTransparente(CAMINHO_WALK_5, &quadrosAndando[4]);
    ok &= carregarQuadroComFundoTransparente(CAMINHO_JUMP_RIGHT, &quadrosPulo[0]);
    ok &= carregarQuadroComFundoTransparente(CAMINHO_JUMP_LEFT, &quadrosPulo[1]);

    if (!ok) {
        limparAnimacao();
        printf("[ANIM] Falha ao carregar os frames de animacao; usando fallback.\n");
        return;
    }

    g_animacaoCarregada = 1;
    printf("[ANIM] Frames de parado, caminhada e pulo carregados com sucesso.\n");
}


int animCarregada(void) { return g_animacaoCarregada; }


void animUpdate(AnimPlayer* anim,
                float dt,
                float velX,
                float velY,
                int noChao,
                int direcao)
{
    AnimEstado novoEstado;
    DefinicaoAnimacao *defAnim;
    float duracaoQuadro;
    float velocidadeAbsolutaX;

    if (!anim) return;

    anim->espelhar = (direcao < 0) ? 1 : 0;
    velocidadeAbsolutaX = velX < 0.0f ? -velX : velX;
    if (!noChao || velY > 0.01f || velY < -0.01f) {
        novoEstado = ANIM_JUMP;
    } else {
        novoEstado = (velocidadeAbsolutaX > 0.003f) ? ANIM_WALK : ANIM_IDLE;
    }

    definirEstado(anim, novoEstado);

    if (!g_animacaoCarregada || anim->finalizado) return;

    defAnim = &definicoes[anim->estado];
    duracaoQuadro = 1.0f / defAnim->anim_spd;
    anim->timer += dt;

    while (anim->timer >= duracaoQuadro) {
        anim->timer -= duracaoQuadro;
        anim->quadro++;
        if (anim->quadro >= defAnim->total) {
            if (defAnim->loop) {
                anim->quadro = 0;
            } else {
                anim->quadro = defAnim->total - 1;
                anim->finalizado = 1;
                break;
            }
        }
    }
}


void animDraw(const AnimPlayer* anim, float posX, float posY, float largura, float altura)
{
    const DefinicaoAnimacao *defAnim;
    const Quadro *quad;
    int espelharDesenho;
    float x0, x1, y0, y1;
    float drawW, drawH;

    if (!anim || !g_animacaoCarregada) return;

    defAnim = &definicoes[anim->estado];
    quad = &defAnim->quadros[anim->quadro];
    espelharDesenho = anim->espelhar;
    if (anim->estado == ANIM_JUMP) {
        quad = &quadrosPulo[anim->espelhar ? 1 : 0];
        
        espelharDesenho = 0;
    }
    if (!quad->textura || quad->altura <= 0) return;

    drawH = altura;
    drawW = drawH * ((float)quad->largura / (float)quad->altura);
    if (drawW > largura * 1.25f) {
        float fator = (largura * 1.25f) / drawW;
        drawW *= fator;
        drawH *= fator;
    }

    x0 = posX - drawW * 0.5f;
    x1 = posX + drawW * 0.5f;
    y0 = posY;
    y1 = posY + drawH;

    glEnable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glBindTexture(GL_TEXTURE_2D, quad->textura);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);

    glBegin(GL_QUADS);
    if (espelharDesenho) {
        glTexCoord2f(1.0f, 0.0f); glVertex2f(x0, y0);
        glTexCoord2f(0.0f, 0.0f); glVertex2f(x1, y0);
        glTexCoord2f(0.0f, 1.0f); glVertex2f(x1, y1);
        glTexCoord2f(1.0f, 1.0f); glVertex2f(x0, y1);
    } else {
        glTexCoord2f(0.0f, 0.0f); glVertex2f(x0, y0);
        glTexCoord2f(1.0f, 0.0f); glVertex2f(x1, y0);
        glTexCoord2f(1.0f, 1.0f); glVertex2f(x1, y1);
        glTexCoord2f(0.0f, 1.0f); glVertex2f(x0, y1);
    }
    glEnd();

    glDisable(GL_TEXTURE_2D);
}
