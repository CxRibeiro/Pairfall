#include "menus.h"

#include <GL/glut.h>
#include <stdbool.h>
#include <ctype.h>
#include <direct.h>
#include <math.h>
#include <shellapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sound.h"

typedef enum { MENU, INICIANDO, JOGANDO, PAUSADO, VITORIA, FIM_DE_JOGO } EstadoJogo;
typedef struct { float x, y, w, h; } Retangulo;

#define WIDTH 1100
#define HEIGHT 650

enum {
    MENU_BUTTON_NONE = -1,
    MENU_BUTTON_PLAY = 0,
    MENU_BUTTON_GALLERY = 1,
    MENU_BUTTON_CONFIG = 2,
    MENU_BUTTON_CREDITS = 3,
    MENU_BUTTON_EXIT = 4,
    MENU_BUTTON_MUTE = 5,
    MENU_BUTTON_BACK = 6,
    MENU_BUTTON_SLIDER = 7
};

enum {
    PAUSE_BUTTON_NONE = -1,
    PAUSE_BUTTON_RESUME = 0,
    PAUSE_BUTTON_RESTART = 1,
    PAUSE_BUTTON_MAIN_MENU = 2,
    PAUSE_BUTTON_CONFIG = 3,
    PAUSE_BUTTON_EXIT = 4,
    PAUSE_BUTTON_MUTE = 5,
    PAUSE_BUTTON_BACK = 6,
    PAUSE_BUTTON_SLIDER = 7
};

extern EstadoJogo estadoAtual;
extern int contadorInicio;
extern int contadorFrames;
extern int fase;
extern int mortesPorFase[3];
extern int estrelasPorFase[3];

Retangulo criarRetangulo(float x, float y, float w, float h);
bool colide(Retangulo a, Retangulo b);
void carregarFase(int lvl);
void resetarEstatisticasPartida(void);
void registrarHistorico(const char* event);

void desenharTexto(float x, float y, const char* text);
void desenharTextoCentralizado(float x, float y, const char* text);
void desenharTextoGrande(float x, float y, const char* text, float scale);
void desenharTextoGrandeCentralizado(float x, float y, const char* text, float scale);
float medirTextoStrokePtBr(void* font, const char* text);
void desenharTituloMenuPrincipal(float x, float y);
void desenharEstrela(float cx, float cy, float outerR, float innerR);
void desenharEstrelasHud(float x, float y, int total, int filled);


#define PAINEL_ESQ_X  90.0f
#define PAINEL_W     420.0f
#define PAINEL_GAP    20.0f
#define BOTAO_X    (PAINEL_ESQ_X + 18.0f)
#define BOTAO_W    (PAINEL_W - 36.0f)
#define BOTAO_H    50.0f
#define BOTAO_ESP  10.0f
#define BOTAO_BASE 380.0f


#define PAUSE_PX  (WIDTH / 2.0f - 210.0f)
#define PAUSE_PW  420.0f
#define PAUSE_PY   80.0f
#define PAUSE_PH  490.0f
#define PBX  (PAUSE_PX + 30.0f)
#define PBW  (PAUSE_PW - 60.0f)
#define PBH  48.0f
#define PBY0 (PAUSE_PY + PAUSE_PH - 175.0f)
#define PBY1 (PBY0 - 58.0f)
#define PBY2 (PBY1 - 58.0f)
#define PBY3 (PBY2 - 58.0f)
#define PBY4 (PBY3 - 58.0f)

static int destaqueMenu = MENU_BUTTON_NONE;
static int destaquePause = PAUSE_BUTTON_NONE;
static bool menuConfiguracaoSom = false;
static bool menuCreditos = false;
static bool pauseConfiguracaoSom = false;
static bool arrastandoVolume = false;
static bool arrastandoVolumeMenu = false;
static bool arrasteVolumeAlterado = false;
static float volumeGlobal = 1.0f;
static bool somMutado = false;

static Retangulo menuConfigMuteButton = {0,0,0,0};
static Retangulo menuConfigBackButton = {0,0,0,0};
static Retangulo menuConfigSliderRect = {0,0,0,0};

static Retangulo pauseResumeButton = {0,0,0,0};
static Retangulo pauseRestartButton = {0,0,0,0};
static Retangulo pauseMainMenuButton = {0,0,0,0};
static Retangulo pauseConfigButton = {0,0,0,0};
static Retangulo pauseQuitButton = {0,0,0,0};
static Retangulo pauseVolumeSliderRect = {0,0,0,0};
static Retangulo pauseMuteButton = {0,0,0,0};
static Retangulo pauseBackButton = {0,0,0,0};

static void sincronizarEstadoSom(void) {
    if (!somMutado) {
        int volume = soundGetVolume();
        if (volume < 0) volume = 0;
        if (volume > 100) volume = 100;
        volumeGlobal = (float)volume / 100.0f;
    }
}

static void aplicarVolumeAudio(void) {
    int vol = somMutado ? 0 : (int)(volumeGlobal * 100.0f + 0.5f);
    if (vol < 0) vol = 0;
    if (vol > 100) vol = 100;
    soundSetVolume(vol);
}

static int dentroRect(float mx, float my, Retangulo r) {
    return mx >= r.x && mx <= r.x + r.w && my >= r.y && my <= r.y + r.h;
}

static float pixelsTelaParaVirtualX(float pixels) {
    int winW = glutGet(GLUT_WINDOW_WIDTH);
    if (winW <= 0) return pixels;
    return pixels * (float)WIDTH / (float)winW;
}

static float pixelsTelaParaVirtualY(float pixels) {
    int winH = glutGet(GLUT_WINDOW_HEIGHT);
    if (winH <= 0) return pixels;
    return pixels * (float)HEIGHT / (float)winH;
}

static float medirTextoBitmapVirtual(void* font, const char* text) {
    void* fonteBitmap = font ? font : GLUT_BITMAP_HELVETICA_18;
    return (float)glutBitmapLength(fonteBitmap, (const unsigned char*)text) * pixelsTelaParaVirtualX(1.0f);
}

void menuLimparEstadoPause(void) {
    arrastandoVolume = false;
    arrastandoVolumeMenu = false;
    arrasteVolumeAlterado = false;
    pauseConfiguracaoSom = false;
    destaquePause = PAUSE_BUTTON_NONE;
}

static void desenharDivisorMenu(float x, float y, float w, float r, float g, float b) {
    glBegin(GL_QUADS);
    glColor4f(r, g, b, 0.0f); glVertex2f(x,        y);
    glColor4f(r, g, b, 0.9f); glVertex2f(x+w*0.5f, y);
    glColor4f(r, g, b, 0.9f); glVertex2f(x+w*0.5f, y+1.5f);
    glColor4f(r, g, b, 0.0f); glVertex2f(x,        y+1.5f);
    glEnd();

    glBegin(GL_QUADS);
    glColor4f(r, g, b, 0.9f); glVertex2f(x+w*0.5f, y);
    glColor4f(r, g, b, 0.0f); glVertex2f(x+w,      y);
    glColor4f(r, g, b, 0.0f); glVertex2f(x+w,      y+1.5f);
    glColor4f(r, g, b, 0.9f); glVertex2f(x+w*0.5f, y+1.5f);
    glEnd();
}

static void desenharTeclaBadge(float x, float y, float w, float h,
                               float br, float bg, float bb,
                               float fr, float fg, float fb,
                               const char* rotulo) {
    float len;
    int i;
    float tx;
    float ty;

    glColor4f(br, bg, bb, 0.25f);
    glBegin(GL_QUADS);
    glVertex2f(x, y);     glVertex2f(x+w, y);
    glVertex2f(x+w, y+h); glVertex2f(x,   y+h);
    glEnd();

    glColor4f(br, bg, bb, 0.75f);
    glLineWidth(1.5f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(x, y);     glVertex2f(x+w, y);
    glVertex2f(x+w, y+h); glVertex2f(x,   y+h);
    glEnd();
    glLineWidth(1.0f);

    len = medirTextoBitmapVirtual(GLUT_BITMAP_HELVETICA_12, rotulo);
    tx = x + (w - len) * 0.5f;
    ty = y + (h - pixelsTelaParaVirtualY(12.0f)) * 0.5f + pixelsTelaParaVirtualY(3.0f);
    glColor3f(fr, fg, fb);
    glRasterPos2f(tx, ty);
    for (i = 0; rotulo[i]; i++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, rotulo[i]);
}

static float posYBotaoMenu(int idx) {
    return BOTAO_BASE - idx * (BOTAO_H + BOTAO_ESP);
}

static Retangulo retBotaoMenu(int idx) {
    return criarRetangulo(BOTAO_X, posYBotaoMenu(idx), BOTAO_W, BOTAO_H);
}

static int cliqueBotaoMenu(float mx, float my, int idx) {
    Retangulo r = retBotaoMenu(idx);
    return dentroRect(mx, my, r);
}

static void desenharBotaoMenu(Retangulo r, const char* label, bool selected) {
    float rC = 0.20f;
    float gC = 0.85f;
    float bC = 0.35f;
    float textW;
    int i;

    if (strcmp(label, "GALERIA") == 0) {
        rC = 0.25f; gC = 0.55f; bC = 0.95f;
    } else if (strcmp(label, "CONFIGURACOES") == 0) {
        rC = 0.20f; gC = 0.75f; bC = 0.90f;
    } else if (strcmp(label, "CREDITOS") == 0) {
        rC = 0.90f; gC = 0.78f; bC = 0.15f;
    } else if (strcmp(label, "SAIR") == 0) {
        rC = 0.90f; gC = 0.18f; bC = 0.18f;
    }

    glColor4f(rC * 0.3f, gC * 0.3f, bC * 0.3f, selected ? 0.55f : 0.22f);
    glBegin(GL_QUADS);
    glVertex2f(r.x,     r.y);
    glVertex2f(r.x+r.w, r.y);
    glVertex2f(r.x+r.w, r.y+r.h);
    glVertex2f(r.x,     r.y+r.h);
    glEnd();

    glColor4f(rC, gC, bC, selected ? 1.0f : 0.55f);
    glLineWidth(selected ? 2.5f : 1.5f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(r.x,     r.y);
    glVertex2f(r.x+r.w, r.y);
    glVertex2f(r.x+r.w, r.y+r.h);
    glVertex2f(r.x,     r.y+r.h);
    glEnd();
    glLineWidth(1.0f);

    if (selected) {
        glColor3f(rC, gC, bC);
        glBegin(GL_TRIANGLES);
        glVertex2f(r.x + 14.0f, r.y + r.h / 2.0f - 9.0f);
        glVertex2f(r.x + 14.0f, r.y + r.h / 2.0f + 9.0f);
        glVertex2f(r.x + 28.0f, r.y + r.h / 2.0f);
        glEnd();
    }

    textW = medirTextoBitmapVirtual(GLUT_BITMAP_HELVETICA_18, label);
    glColor3f(selected ? 1.0f : rC * 0.8f + 0.2f,
              selected ? 1.0f : gC * 0.8f + 0.2f,
              selected ? 1.0f : bC * 0.8f + 0.2f);
    glRasterPos2f(r.x + (r.w - textW) * 0.5f, r.y + r.h / 2.0f - pixelsTelaParaVirtualY(6.0f));
    for (i = 0; label[i]; i++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, label[i]);
}

static Retangulo desenhaBotaoPause(float bx, float by, float bw, float bh,
                                   const char* label,
                                   float rC, float gC, float bC,
                                   int hovered) {
    float textW;
    int i;

    glColor4f(rC * 0.25f, gC * 0.25f, bC * 0.25f, hovered ? 0.60f : 0.25f);
    glBegin(GL_QUADS);
    glVertex2f(bx,    by);
    glVertex2f(bx+bw, by);
    glVertex2f(bx+bw, by+bh);
    glVertex2f(bx,    by+bh);
    glEnd();

    glColor4f(rC, gC, bC, hovered ? 1.0f : 0.65f);
    glLineWidth(hovered ? 2.5f : 1.5f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(bx,    by);
    glVertex2f(bx+bw, by);
    glVertex2f(bx+bw, by+bh);
    glVertex2f(bx,    by+bh);
    glEnd();
    glLineWidth(1.0f);

    if (hovered) {
        glColor3f(rC, gC, bC);
        glBegin(GL_TRIANGLES);
        glVertex2f(bx + 10.0f, by + bh / 2.0f - 7.0f);
        glVertex2f(bx + 10.0f, by + bh / 2.0f + 7.0f);
        glVertex2f(bx + 22.0f, by + bh / 2.0f);
        glEnd();
    }

    textW = medirTextoBitmapVirtual(GLUT_BITMAP_HELVETICA_18, label);
    glColor3f(hovered ? 1.0f : rC * 0.85f + 0.15f,
              hovered ? 1.0f : gC * 0.85f + 0.15f,
              hovered ? 1.0f : bC * 0.85f + 0.15f);
    glRasterPos2f(bx + (bw - textW) * 0.5f, by + bh / 2.0f - pixelsTelaParaVirtualY(6.0f));
    for (i = 0; label[i]; i++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, label[i]);

    return criarRetangulo(bx, by, bw, bh);
}

static int botaoMenuEm(float x, float y) {
    if (menuCreditos) return MENU_BUTTON_NONE;

    if (menuConfiguracaoSom) {
        if (dentroRect(x, y, menuConfigSliderRect)) return MENU_BUTTON_SLIDER;
        if (dentroRect(x, y, menuConfigMuteButton)) return MENU_BUTTON_MUTE;
        if (dentroRect(x, y, menuConfigBackButton)) return MENU_BUTTON_BACK;
        return MENU_BUTTON_NONE;
    }

    if (cliqueBotaoMenu(x, y, 0)) return MENU_BUTTON_PLAY;
    if (cliqueBotaoMenu(x, y, 1)) return MENU_BUTTON_GALLERY;
    if (cliqueBotaoMenu(x, y, 2)) return MENU_BUTTON_CONFIG;
    if (cliqueBotaoMenu(x, y, 3)) return MENU_BUTTON_CREDITS;
    if (cliqueBotaoMenu(x, y, 4)) return MENU_BUTTON_EXIT;
    return MENU_BUTTON_NONE;
}

static int botaoPauseEm(float x, float y) {
    if (pauseConfiguracaoSom) {
        if (dentroRect(x, y, pauseVolumeSliderRect)) return PAUSE_BUTTON_SLIDER;
        if (dentroRect(x, y, pauseMuteButton)) return PAUSE_BUTTON_MUTE;
        if (dentroRect(x, y, pauseBackButton)) return PAUSE_BUTTON_BACK;
        return PAUSE_BUTTON_NONE;
    }

    if (dentroRect(x, y, pauseResumeButton)) return PAUSE_BUTTON_RESUME;
    if (dentroRect(x, y, pauseRestartButton)) return PAUSE_BUTTON_RESTART;
    if (dentroRect(x, y, pauseMainMenuButton)) return PAUSE_BUTTON_MAIN_MENU;
    if (dentroRect(x, y, pauseConfigButton)) return PAUSE_BUTTON_CONFIG;
    if (dentroRect(x, y, pauseQuitButton)) return PAUSE_BUTTON_EXIT;
    return PAUSE_BUTTON_NONE;
}

static void atualizarVolumeMenu(float gx) {
    float novoVol = (gx - menuConfigSliderRect.x) / menuConfigSliderRect.w;
    if (novoVol < 0.0f) novoVol = 0.0f;
    if (novoVol > 1.0f) novoVol = 1.0f;
    volumeGlobal = novoVol;
    aplicarVolumeAudio();
}

static void atualizarVolumePause(float gx) {
    float novoVol = (gx - pauseVolumeSliderRect.x) / pauseVolumeSliderRect.w;
    if (novoVol < 0.0f) novoVol = 0.0f;
    if (novoVol > 1.0f) novoVol = 1.0f;
    volumeGlobal = novoVol;
    aplicarVolumeAudio();
}

void iniciarNovoJogo(const char* event) {
    estadoAtual = INICIANDO;
    contadorInicio = 3;
    contadorFrames = 0;
    fase = 1;
    arrastandoVolume = false;
    arrastandoVolumeMenu = false;
    arrasteVolumeAlterado = false;
    menuConfiguracaoSom = false;
    menuCreditos = false;
    pauseConfiguracaoSom = false;
    destaqueMenu = MENU_BUTTON_NONE;
    destaquePause = PAUSE_BUTTON_NONE;
    resetarEstatisticasPartida();
    carregarFase(1);
    registrarHistorico(event);
}

void abrirPastaCapturas(void) {
    _mkdir("screenshots");
    ShellExecuteA(NULL, "open", "screenshots", NULL, NULL, SW_SHOWNORMAL);
    registrarHistorico("Pasta de prints aberta");
}

void voltarAoMenuPrincipal(void) {
    soundStopAll();
    arrastandoVolume = false;
    arrastandoVolumeMenu = false;
    arrasteVolumeAlterado = false;
    menuConfiguracaoSom = false;
    menuCreditos = false;
    pauseConfiguracaoSom = false;
    destaqueMenu = MENU_BUTTON_NONE;
    destaquePause = PAUSE_BUTTON_NONE;
    estadoAtual = MENU;
    registrarHistorico("Voltou ao menu inicial");
}

static void desenharConfigSomMenu(void) {
    float t = (float)glutGet(GLUT_ELAPSED_TIME);
    float pulso = 0.65f + 0.35f * sinf(t * 0.0025f);
    float px = 280.0f;
    float py = 130.0f;
    float pw = 540.0f;
    float ph = 370.0f;
    float cx = px + pw * 0.5f;
    int len;
    int i;

    glColor4f(0.0f, 0.0f, 0.0f, 0.82f);
    glBegin(GL_QUADS);
    glVertex2f(0,0); glVertex2f(WIDTH,0);
    glVertex2f(WIDTH,HEIGHT); glVertex2f(0,HEIGHT);
    glEnd();

    glColor4f(0.04f, 0.05f, 0.10f, 0.98f);
    glBegin(GL_QUADS);
    glVertex2f(px,py); glVertex2f(px+pw,py);
    glVertex2f(px+pw,py+ph); glVertex2f(px,py+ph);
    glEnd();

    glColor4f(0.20f * pulso, 0.75f * pulso, 0.90f * pulso, 0.90f);
    glLineWidth(2.5f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(px,py); glVertex2f(px+pw,py);
    glVertex2f(px+pw,py+ph); glVertex2f(px,py+ph);
    glEnd();
    glLineWidth(1.0f);

    {
        float sz = 12.0f;
        glColor3f(0.20f * pulso, 0.75f * pulso, 0.90f * pulso);
        glLineWidth(2.0f);
        glBegin(GL_LINE_STRIP);
        glVertex2f(px,py+sz); glVertex2f(px,py); glVertex2f(px+sz,py);
        glEnd();
        glBegin(GL_LINE_STRIP);
        glVertex2f(px+pw-sz,py); glVertex2f(px+pw,py); glVertex2f(px+pw,py+sz);
        glEnd();
        glBegin(GL_LINE_STRIP);
        glVertex2f(px,py+ph-sz); glVertex2f(px,py+ph); glVertex2f(px+sz,py+ph);
        glEnd();
        glBegin(GL_LINE_STRIP);
        glVertex2f(px+pw-sz,py+ph); glVertex2f(px+pw,py+ph); glVertex2f(px+pw,py+ph-sz);
        glEnd();
        glLineWidth(1.0f);
    }

    {
        const char* titulo = "CONFIGURACOES";
        float escala = 0.18f;
        float tw = medirTextoStrokePtBr(GLUT_STROKE_ROMAN, titulo) * escala;
        glColor3f(0.05f,0.20f,0.28f);
        desenharTextoGrande(cx - tw * 0.5f + 2.0f, py + ph - 36.0f, titulo, escala);
        glColor3f(0.20f + 0.10f * pulso, 0.75f + 0.10f * pulso, 0.90f);
        desenharTextoGrande(cx - tw * 0.5f, py + ph - 34.0f, titulo, escala);
    }
    desenharDivisorMenu(px + 20.0f, py + ph - 50.0f, pw - 40.0f, 0.20f, 0.75f, 0.90f);

    glColor3f(0.75f, 0.85f, 1.0f);
    glRasterPos2f(cx - medirTextoBitmapVirtual(GLUT_BITMAP_HELVETICA_18, "VOLUME") * 0.5f, py + ph - 86.0f);
    {
        const char* s = "VOLUME";
        for (i = 0; s[i]; i++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, s[i]);
    }

    {
        float barX = px + 60.0f;
        float barY = py + ph - 130.0f;
        float barW = pw - 120.0f;
        float barH = 20.0f;
        float fillW = barW * (somMutado ? 0.0f : volumeGlobal);
        char buf[16];
        int pct = somMutado ? 0 : (int)(volumeGlobal * 100.0f + 0.5f);

        glColor4f(0.12f,0.18f,0.28f,0.95f);
        glBegin(GL_QUADS);
        glVertex2f(barX,barY); glVertex2f(barX+barW,barY);
        glVertex2f(barX+barW,barY+barH); glVertex2f(barX,barY+barH);
        glEnd();

        if (fillW > 0.0f) {
            glColor4f(0.20f,0.75f,0.90f,0.95f);
            glBegin(GL_QUADS);
            glVertex2f(barX,barY); glVertex2f(barX+fillW,barY);
            glVertex2f(barX+fillW,barY+barH); glVertex2f(barX,barY+barH);
            glEnd();
        }

        glColor4f(0.30f,0.70f,0.90f,0.80f);
        glLineWidth(1.5f);
        glBegin(GL_LINE_LOOP);
        glVertex2f(barX,barY); glVertex2f(barX+barW,barY);
        glVertex2f(barX+barW,barY+barH); glVertex2f(barX,barY+barH);
        glEnd();
        glLineWidth(1.0f);

        glColor3f(1.0f,1.0f,1.0f);
        glBegin(GL_QUADS);
        glVertex2f(barX+fillW-5.0f, barY-5.0f);
        glVertex2f(barX+fillW+5.0f, barY-5.0f);
        glVertex2f(barX+fillW+5.0f, barY+barH+5.0f);
        glVertex2f(barX+fillW-5.0f, barY+barH+5.0f);
        glEnd();

        sprintf(buf, "%d%%", pct);
        glColor3f(0.75f,0.85f,1.0f);
        glRasterPos2f(cx - medirTextoBitmapVirtual(GLUT_BITMAP_HELVETICA_12, buf) * 0.5f, barY - pixelsTelaParaVirtualY(14.0f));
        for (i = 0; buf[i]; i++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, buf[i]);

        menuConfigSliderRect = criarRetangulo(barX, barY - 5.0f, barW, barH + 10.0f);
    }

    desenharDivisorMenu(px + 20.0f, py + ph - 155.0f, pw - 40.0f, 0.20f, 0.60f, 0.75f);

    {
        float bx = cx - 140.0f;
        float by = py + ph - 215.0f;
        float bw = 280.0f;
        float bh = 46.0f;
        const char* muteLabel = somMutado ? "ATIVAR SOM" : "SILENCIAR";
        float mr = somMutado ? 0.90f : 0.35f;
        float mg = somMutado ? 0.35f : 0.80f;
        float mb = somMutado ? 0.35f : 0.35f;

        menuConfigMuteButton = criarRetangulo(bx,by,bw,bh);
        glColor4f(mr * 0.25f, mg * 0.25f, mb * 0.25f, 0.50f);
        glBegin(GL_QUADS);
        glVertex2f(bx,by); glVertex2f(bx+bw,by);
        glVertex2f(bx+bw,by+bh); glVertex2f(bx,by+bh);
        glEnd();

        glColor4f(mr,mg,mb,0.85f);
        glLineWidth(2.0f);
        glBegin(GL_LINE_LOOP);
        glVertex2f(bx,by); glVertex2f(bx+bw,by);
        glVertex2f(bx+bw,by+bh); glVertex2f(bx,by+bh);
        glEnd();
        glLineWidth(1.0f);

        glColor3f(1.0f,1.0f,1.0f);
        glRasterPos2f(bx + (bw - medirTextoBitmapVirtual(GLUT_BITMAP_HELVETICA_18, muteLabel)) * 0.5f,
                      by + bh / 2.0f - pixelsTelaParaVirtualY(6.0f));
        for (i = 0; muteLabel[i]; i++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, muteLabel[i]);
    }

    {
        float bx = cx - 140.0f;
        float by = py + 30.0f;
        float bw = 280.0f;
        float bh = 46.0f;

        menuConfigBackButton = criarRetangulo(bx,by,bw,bh);
        glColor4f(0.14f,0.14f,0.18f,0.60f);
        glBegin(GL_QUADS);
        glVertex2f(bx,by); glVertex2f(bx+bw,by);
        glVertex2f(bx+bw,by+bh); glVertex2f(bx,by+bh);
        glEnd();

        glColor4f(0.45f,0.45f,0.55f,0.80f);
        glLineWidth(1.5f);
        glBegin(GL_LINE_LOOP);
        glVertex2f(bx,by); glVertex2f(bx+bw,by);
        glVertex2f(bx+bw,by+bh); glVertex2f(bx,by+bh);
        glEnd();
        glLineWidth(1.0f);

        glColor3f(0.75f,0.75f,0.85f);
        glRasterPos2f(bx + (bw - medirTextoBitmapVirtual(GLUT_BITMAP_HELVETICA_18, "< VOLTAR")) * 0.5f,
                      by + bh / 2.0f - pixelsTelaParaVirtualY(6.0f));
        {
            const char* s = "< VOLTAR";
            for (i = 0; s[i]; i++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, s[i]);
        }
    }
}

static void desenharTelaCreditos(void) {
    float t = (float)glutGet(GLUT_ELAPSED_TIME);
    float pulso = 0.70f + 0.30f * sinf(t * 0.0025f);

    glColor4f(0.0f, 0.0f, 0.0f, 0.82f);
    glBegin(GL_QUADS);
    glVertex2f(0, 0); glVertex2f(WIDTH, 0);
    glVertex2f(WIDTH, HEIGHT); glVertex2f(0, HEIGHT);
    glEnd();

    {
        float px = 280.0f;
        float py = 100.0f;
        float pw = 540.0f;
        float ph = 450.0f;

        glColor4f(0.04f, 0.06f, 0.12f, 0.97f);
        glBegin(GL_QUADS);
        glVertex2f(px, py); glVertex2f(px+pw, py);
        glVertex2f(px+pw, py+ph); glVertex2f(px, py+ph);
        glEnd();

        glColor4f(0.92f * pulso, 0.78f * pulso, 0.25f * pulso, 0.95f);
        glLineWidth(3.0f);
        glBegin(GL_LINE_LOOP);
        glVertex2f(px, py); glVertex2f(px+pw, py);
        glVertex2f(px+pw, py+ph); glVertex2f(px, py+ph);
        glEnd();
        glLineWidth(1.0f);

        {
            float sz = 14.0f;
            glColor3f(0.92f * pulso, 0.78f * pulso, 0.25f * pulso);
            glLineWidth(2.5f);
            glBegin(GL_LINE_STRIP);
            glVertex2f(px, py+sz); glVertex2f(px, py); glVertex2f(px+sz, py);
            glEnd();
            glBegin(GL_LINE_STRIP);
            glVertex2f(px+pw-sz, py); glVertex2f(px+pw, py); glVertex2f(px+pw, py+sz);
            glEnd();
            glBegin(GL_LINE_STRIP);
            glVertex2f(px, py+ph-sz); glVertex2f(px, py+ph); glVertex2f(px+sz, py+ph);
            glEnd();
            glBegin(GL_LINE_STRIP);
            glVertex2f(px+pw-sz, py+ph); glVertex2f(px+pw, py+ph); glVertex2f(px+pw, py+ph-sz);
            glEnd();
            glLineWidth(1.0f);
        }

        {
            const char* titulo = "CREDITOS";
            float escala = 0.22f;
            float cx = px + pw * 0.5f;
            float tw = medirTextoStrokePtBr(GLUT_STROKE_ROMAN, titulo) * escala;
            glColor3f(0.05f, 0.25f, 0.10f);
            desenharTextoGrande(cx - tw * 0.5f + 2.0f, py + ph - 38.0f, titulo, escala);
            glColor3f(0.28f + 0.12f * pulso, 0.95f + 0.05f * pulso, 0.38f);
            desenharTextoGrande(cx - tw * 0.5f, py + ph - 36.0f, titulo, escala);
        }

        desenharDivisorMenu(px+20.0f, py+ph-54.0f, pw-40.0f, 0.20f, 0.82f, 0.45f);

        {
            float secY = py + ph - 90.0f;
            float cx = px + pw * 0.5f;
            const char* tituloSecao = "DESENVOLVIMENTO - JOGO";
            const char* nomesSecao = "Caua Ribeiro  |  Cristhian Pereira";

            glColor3f(0.40f, 0.80f, 1.0f);
            glRasterPos2f(cx - medirTextoBitmapVirtual(GLUT_BITMAP_HELVETICA_18, tituloSecao) * 0.5f, secY);
            {
                int i;
                for (i = 0; tituloSecao[i]; i++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, tituloSecao[i]);
            }

            glColor3f(0.85f, 0.92f, 1.0f);
            glRasterPos2f(cx - medirTextoBitmapVirtual(GLUT_BITMAP_HELVETICA_12, nomesSecao) * 0.5f, secY - 22.0f);
            {
                int i;
                for (i = 0; nomesSecao[i]; i++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, nomesSecao[i]);
            }
        }

        desenharDivisorMenu(px+30.0f, py+ph-132.0f, pw-60.0f, 0.20f, 0.60f, 0.80f);

        {
            float secY = py + ph - 162.0f;
            float cx = px + pw * 0.5f;
            const char* tituloSecao = "DESENVOLVIMENTO - MENU";
            const char* nomesSecao = "Beatriz Vieira  |  Maria Sophia";

            glColor3f(0.90f, 0.55f, 1.0f);
            glRasterPos2f(cx - medirTextoBitmapVirtual(GLUT_BITMAP_HELVETICA_18, tituloSecao) * 0.5f, secY);
            {
                int i;
                for (i = 0; tituloSecao[i]; i++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, tituloSecao[i]);
            }

            glColor3f(0.93f, 0.85f, 1.0f);
            glRasterPos2f(cx - medirTextoBitmapVirtual(GLUT_BITMAP_HELVETICA_12, nomesSecao) * 0.5f, secY - 22.0f);
            {
                int i;
                for (i = 0; nomesSecao[i]; i++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, nomesSecao[i]);
            }
        }

        desenharDivisorMenu(px+30.0f, py+ph-204.0f, pw-60.0f, 0.70f, 0.40f, 0.90f);

        {
            float secY = py + ph - 234.0f;
            float cx = px + pw * 0.5f;
            const char* tituloSecao = "SOM E ANIMACOES";
            const char* nomesSecao = "Lucas Aparecido";

            glColor3f(1.0f, 0.80f, 0.25f);
            glRasterPos2f(cx - medirTextoBitmapVirtual(GLUT_BITMAP_HELVETICA_18, tituloSecao) * 0.5f, secY);
            {
                int i;
                for (i = 0; tituloSecao[i]; i++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, tituloSecao[i]);
            }

            glColor3f(1.0f, 0.95f, 0.75f);
            glRasterPos2f(cx - medirTextoBitmapVirtual(GLUT_BITMAP_HELVETICA_12, nomesSecao) * 0.5f, secY - 22.0f);
            {
                int i;
                for (i = 0; nomesSecao[i]; i++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, nomesSecao[i]);
            }
        }

        desenharDivisorMenu(px+20.0f, py+ph-278.0f, pw-40.0f, 0.90f, 0.78f, 0.15f);

        {
            float cx = px + pw * 0.5f;
            glColor3f(1.0f * pulso, 0.88f * pulso, 0.20f * pulso);
            desenharEstrela(cx - 60.0f, py+ph-310.0f, 8.0f, 3.5f);
            desenharEstrela(cx,         py+ph-310.0f, 8.0f, 3.5f);
            desenharEstrela(cx + 60.0f, py+ph-310.0f, 8.0f, 3.5f);
        }

        if (sinf(t * 0.005f) > 0.0f) {
            float cx = px + pw * 0.5f;
            glColor4f(0.70f * pulso, 0.72f * pulso, 0.75f * pulso, 0.80f);
            glRasterPos2f(cx - medirTextoBitmapVirtual(GLUT_BITMAP_HELVETICA_12, "Clique para fechar") * 0.5f, py + 22.0f);
            {
                const char* s = "Clique para fechar";
                int i;
                for (i = 0; s[i]; i++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, s[i]);
            }
        }
    }
}

void desenharTelaMenu(void) {
    float t = (float)glutGet(GLUT_ELAPSED_TIME);
    float pulso = 0.65f + 0.35f * sinf(t * 0.0025f);
    float pisca = (sinf(t * 0.006f) > 0.0f) ? 1.0f : 0.0f;
    Retangulo botao;

    sincronizarEstadoSom();

    glBegin(GL_QUADS);
    glColor3f(0.01f,0.01f,0.04f); glVertex2f(0,      HEIGHT);
    glColor3f(0.02f,0.02f,0.06f); glVertex2f(WIDTH,  HEIGHT);
    glColor3f(0.01f,0.01f,0.03f); glVertex2f(WIDTH,  0);
    glColor3f(0.01f,0.01f,0.03f); glVertex2f(0,      0);
    glEnd();

    {
        static const float estrelas[][3] = {
            {60,590,1.6f},{180,615,1.3f},{310,585,1.8f},{440,610,1.5f},
            {570,590,1.7f},{710,608,1.4f},{840,585,1.9f},{970,600,1.6f},
            {1060,615,1.5f},{130,560,1.2f},{480,555,1.4f},{830,548,1.3f},
            {75,95,1.4f},{225,68,1.2f},{415,88,1.6f},{575,58,1.3f},
            {735,82,1.5f},{905,72,1.7f},{1045,52,1.2f},{1082,92,1.4f}
        };
        int i;

        for (i = 0; i < 20; i++) {
            float b = 0.38f + 0.45f * sinf(t * 0.005f + (float)i * 0.78f);
            float s = estrelas[i][2];
            float ex = estrelas[i][0];
            float ey = estrelas[i][1];

            glColor4f(b,b,b*0.95f,0.80f);
            glBegin(GL_QUADS);
            glVertex2f(ex-s,ey-s); glVertex2f(ex+s,ey-s);
            glVertex2f(ex+s,ey+s); glVertex2f(ex-s,ey+s);
            glEnd();

            glColor4f(b,b,b,0.45f);
            glBegin(GL_LINES);
            glVertex2f(ex-s*2.2f,ey); glVertex2f(ex+s*2.2f,ey);
            glVertex2f(ex,ey-s*2.2f); glVertex2f(ex,ey+s*2.2f);
            glEnd();
        }
    }

    {
        float px = PAINEL_ESQ_X;
        float py = 60.0f;
        float pw = PAINEL_W;
        float ph = 530.0f;

        glColor4f(0.03f,0.05f,0.08f,0.93f);
        glBegin(GL_QUADS);
        glVertex2f(px,py); glVertex2f(px+pw,py);
        glVertex2f(px+pw,py+ph); glVertex2f(px,py+ph);
        glEnd();

        glColor4f(0.20f,0.82f,0.45f,0.80f * pulso);
        glLineWidth(2.0f);
        glBegin(GL_LINE_LOOP);
        glVertex2f(px,py); glVertex2f(px+pw,py);
        glVertex2f(px+pw,py+ph); glVertex2f(px,py+ph);
        glEnd();
        glLineWidth(1.0f);

        {
            float sz = 16.0f;
            glColor3f(0.22f, 0.88f, 0.48f);
            glLineWidth(2.5f);
            glBegin(GL_LINE_STRIP);
            glVertex2f(px,py+sz); glVertex2f(px,py); glVertex2f(px+sz,py);
            glEnd();
            glBegin(GL_LINE_STRIP);
            glVertex2f(px+pw-sz,py); glVertex2f(px+pw,py); glVertex2f(px+pw,py+sz);
            glEnd();
            glBegin(GL_LINE_STRIP);
            glVertex2f(px,py+ph-sz); glVertex2f(px,py+ph); glVertex2f(px+sz,py+ph);
            glEnd();
            glBegin(GL_LINE_STRIP);
            glVertex2f(px+pw-sz,py+ph); glVertex2f(px+pw,py+ph); glVertex2f(px+pw,py+ph-sz);
            glEnd();
            glLineWidth(1.0f);
        }
    }

    {
        float cx = PAINEL_ESQ_X + PAINEL_W * 0.5f;
        const char* tituloMenu = "PAIRFALL";
        float tituloScale = 0.34f;
        float tituloTracking = 4.0f;
        float tituloWidth = medirTextoStrokePtBr(GLUT_STROKE_ROMAN, tituloMenu) * tituloScale
            + tituloTracking * (float)(strlen(tituloMenu) - 1);

        glColor3f(1.0f * pulso, 0.88f * pulso, 0.20f * pulso);
        desenharEstrela(cx, 572.0f, 14.0f, 6.0f);
        desenharTituloMenuPrincipal(cx - tituloWidth * 0.5f, 506.0f);
        desenharDivisorMenu(PAINEL_ESQ_X + 18.0f, 480.0f, PAINEL_W - 36.0f, 0.20f, 0.82f, 0.45f);

        if (pisca > 0.5f) {
            glColor4f(1.0f * pulso, 0.80f * pulso, 0.12f * pulso, 0.85f);
            glRasterPos2f(cx - medirTextoBitmapVirtual(GLUT_BITMAP_HELVETICA_12, "ESCOLHA UMA OPCAO") * 0.5f, 462.0f);
            {
                const char* s = "ESCOLHA UMA OPCAO";
                int i;
                for (i = 0; s[i]; i++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, s[i]);
            }
        }

        botao = retBotaoMenu(0);
        desenharBotaoMenu(botao, "JOGAR", destaqueMenu == MENU_BUTTON_PLAY);
        botao = retBotaoMenu(1);
        desenharBotaoMenu(botao, "GALERIA", destaqueMenu == MENU_BUTTON_GALLERY);
        botao = retBotaoMenu(2);
        desenharBotaoMenu(botao, "CONFIGURACOES", destaqueMenu == MENU_BUTTON_CONFIG);
        botao = retBotaoMenu(3);
        desenharBotaoMenu(botao, "CREDITOS", destaqueMenu == MENU_BUTTON_CREDITS);
        botao = retBotaoMenu(4);
        desenharBotaoMenu(botao, "SAIR", destaqueMenu == MENU_BUTTON_EXIT);

        desenharDivisorMenu(PAINEL_ESQ_X + 18.0f, 80.0f, PAINEL_W - 36.0f, 0.20f, 0.82f, 0.45f);
        glColor3f(1.0f * pulso, 0.88f * pulso, 0.20f * pulso);
        desenharEstrela(cx, 70.0f, 14.0f, 6.0f);
    }

    {
        float px = PAINEL_ESQ_X + PAINEL_W + PAINEL_GAP;
        float py = 60.0f;
        float pw = PAINEL_W;
        float ph = 530.0f;

        glColor4f(0.03f,0.05f,0.08f,0.90f);
        glBegin(GL_QUADS);
        glVertex2f(px,py); glVertex2f(px+pw,py);
        glVertex2f(px+pw,py+ph); glVertex2f(px,py+ph);
        glEnd();

        glColor4f(0.20f,0.82f,0.45f,0.70f * pulso);
        glLineWidth(1.8f);
        glBegin(GL_LINE_LOOP);
        glVertex2f(px,py); glVertex2f(px+pw,py);
        glVertex2f(px+pw,py+ph); glVertex2f(px,py+ph);
        glEnd();
        glLineWidth(1.0f);

        {
            float sz = 16.0f;
            glColor3f(0.22f, 0.88f, 0.48f);
            glLineWidth(2.5f);
            glBegin(GL_LINE_STRIP);
            glVertex2f(px,py+sz); glVertex2f(px,py); glVertex2f(px+sz,py);
            glEnd();
            glBegin(GL_LINE_STRIP);
            glVertex2f(px+pw-sz,py); glVertex2f(px+pw,py); glVertex2f(px+pw,py+sz);
            glEnd();
            glBegin(GL_LINE_STRIP);
            glVertex2f(px,py+ph-sz); glVertex2f(px,py+ph); glVertex2f(px+sz,py+ph);
            glEnd();
            glBegin(GL_LINE_STRIP);
            glVertex2f(px+pw-sz,py+ph); glVertex2f(px+pw,py+ph); glVertex2f(px+pw,py+ph-sz);
            glEnd();
            glLineWidth(1.0f);
        }

        {
            glColor3f(0.20f,0.85f,0.40f);
            glRasterPos2f(px + pw * 0.5f - medirTextoBitmapVirtual(GLUT_BITMAP_HELVETICA_18, "CONTROLES") * 0.5f, py + ph - 30.0f);
            {
                const char* s = "CONTROLES";
                int i;
                for (i = 0; s[i]; i++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, s[i]);
            }
        }
        desenharDivisorMenu(px + 20.0f, py + ph - 44.0f, pw - 40.0f, 0.20f, 0.82f, 0.45f);

        glColor3f(0.20f,0.90f,0.40f);
        glRasterPos2f(px + 30.0f, py + ph - 72.0f);
        {
            const char* s = "JOGADOR 1";
            int i;
            for (i = 0; s[i]; i++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, s[i]);
        }
        desenharTeclaBadge(px + 30.0f, py + ph - 108.0f, 28.0f, 22.0f, 0.20f, 0.82f, 0.40f, 0.80f, 1.00f, 0.85f, "W");
        glColor3f(0.65f,0.82f,0.68f);
        glRasterPos2f(px + 66.0f, py + ph - 96.0f);
        {
            const char* s = "Pular";
            int i;
            for (i = 0; s[i]; i++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, s[i]);
        }
        desenharTeclaBadge(px + 30.0f, py + ph - 138.0f, 28.0f, 22.0f, 0.20f, 0.82f, 0.40f, 0.80f, 1.00f, 0.85f, "A");
        desenharTeclaBadge(px + 62.0f, py + ph - 138.0f, 28.0f, 22.0f, 0.20f, 0.82f, 0.40f, 0.80f, 1.00f, 0.85f, "D");
        glColor3f(0.65f,0.82f,0.68f);
        glRasterPos2f(px + 98.0f, py + ph - 126.0f);
        {
            const char* s = "Mover";
            int i;
            for (i = 0; s[i]; i++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, s[i]);
        }

        desenharDivisorMenu(px + 20.0f, py + ph - 160.0f, pw - 40.0f, 0.20f, 0.82f, 0.45f);

        glColor3f(0.40f,0.65f,1.0f);
        glRasterPos2f(px + 30.0f, py + ph - 188.0f);
        {
            const char* s = "JOGADOR 2";
            int i;
            for (i = 0; s[i]; i++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, s[i]);
        }
        desenharTeclaBadge(px + 30.0f, py + ph - 224.0f, 28.0f, 22.0f, 0.30f, 0.55f, 1.0f, 0.80f, 0.90f, 1.0f, "^");
        glColor3f(0.62f,0.75f,0.95f);
        glRasterPos2f(px + 66.0f, py + ph - 212.0f);
        {
            const char* s = "Pular";
            int i;
            for (i = 0; s[i]; i++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, s[i]);
        }
        desenharTeclaBadge(px + 30.0f, py + ph - 254.0f, 28.0f, 22.0f, 0.30f, 0.55f, 1.0f, 0.80f, 0.90f, 1.0f, "<");
        desenharTeclaBadge(px + 62.0f, py + ph - 254.0f, 28.0f, 22.0f, 0.30f, 0.55f, 1.0f, 0.80f, 0.90f, 1.0f, ">");
        glColor3f(0.62f,0.75f,0.95f);
        glRasterPos2f(px + 98.0f, py + ph - 242.0f);
        {
            const char* s = "Mover";
            int i;
            for (i = 0; s[i]; i++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, s[i]);
        }

        desenharDivisorMenu(px + 20.0f, py + ph - 272.0f, pw - 40.0f, 0.90f, 0.78f, 0.15f);

        glColor3f(1.0f,0.90f,0.30f);
        glRasterPos2f(px + 30.0f, py + ph - 300.0f);
        {
            const char* s = "ATALHOS";
            int i;
            for (i = 0; s[i]; i++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, s[i]);
        }
        desenharTeclaBadge(px + 30.0f, py + ph - 336.0f, 28.0f, 22.0f, 0.88f, 0.75f, 0.15f, 1.0f, 0.95f, 0.65f, "S");
        glColor3f(0.88f,0.84f,0.55f);
        glRasterPos2f(px + 66.0f, py + ph - 324.0f);
        {
            const char* s = "Pausar";
            int i;
            for (i = 0; s[i]; i++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, s[i]);
        }
        desenharTeclaBadge(px + 30.0f, py + ph - 366.0f, 28.0f, 22.0f, 0.88f, 0.75f, 0.15f, 1.0f, 0.95f, 0.65f, "P");
        glColor3f(0.88f,0.84f,0.55f);
        glRasterPos2f(px + 66.0f, py + ph - 354.0f);
        {
            const char* s = "Print";
            int i;
            for (i = 0; s[i]; i++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, s[i]);
        }
        desenharTeclaBadge(px + 30.0f, py + ph - 396.0f, 36.0f, 22.0f, 0.88f, 0.75f, 0.15f, 1.0f, 0.95f, 0.65f, "F11");
        glColor3f(0.88f,0.84f,0.55f);
        glRasterPos2f(px + 74.0f, py + ph - 384.0f);
        {
            const char* s = "Tela cheia";
            int i;
            for (i = 0; s[i]; i++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, s[i]);
        }
    }

    if (menuCreditos) desenharTelaCreditos();
    if (menuConfiguracaoSom) desenharConfigSomMenu();
}

void desenharSobreposicaoPause(void) {
    float t = (float)glutGet(GLUT_ELAPSED_TIME);
    float pulso = 0.65f + 0.35f * sinf(t * 0.0025f);

    sincronizarEstadoSom();

    glColor4f(0.0f, 0.0f, 0.0f, 0.72f);
    glBegin(GL_QUADS);
    glVertex2f(0,0); glVertex2f(WIDTH,0);
    glVertex2f(WIDTH,HEIGHT); glVertex2f(0,HEIGHT);
    glEnd();

    if (pauseConfiguracaoSom) {
        float px = WIDTH / 2.0f - 220.0f;
        float py = 130.0f;
        float pw = 440.0f;
        float ph = 360.0f;
        float cx = px + pw * 0.5f;
        int len;
        int i;

        glColor4f(0.04f, 0.05f, 0.10f, 0.98f);
        glBegin(GL_QUADS);
        glVertex2f(px,py); glVertex2f(px+pw,py);
        glVertex2f(px+pw,py+ph); glVertex2f(px,py+ph);
        glEnd();

        glColor4f(0.20f * pulso, 0.75f * pulso, 0.90f * pulso, 0.90f);
        glLineWidth(2.5f);
        glBegin(GL_LINE_LOOP);
        glVertex2f(px,py); glVertex2f(px+pw,py);
        glVertex2f(px+pw,py+ph); glVertex2f(px,py+ph);
        glEnd();
        glLineWidth(1.0f);

        {
            const char* titulo = "CONFIGURACOES";
            float escala = 0.18f;
            float tw = medirTextoStrokePtBr(GLUT_STROKE_ROMAN, titulo) * escala;
            glColor3f(0.05f, 0.20f, 0.28f);
            desenharTextoGrande(cx - tw * 0.5f + 2.0f, py + ph - 36.0f, titulo, escala);
            glColor3f(0.20f + 0.10f * pulso, 0.75f + 0.10f * pulso, 0.90f);
            desenharTextoGrande(cx - tw * 0.5f, py + ph - 34.0f, titulo, escala);
        }
        desenharDivisorMenu(px + 20.0f, py + ph - 50.0f, pw - 40.0f, 0.20f, 0.75f, 0.90f);

        glColor3f(0.75f, 0.85f, 1.0f);
        glRasterPos2f(cx - medirTextoBitmapVirtual(GLUT_BITMAP_HELVETICA_18, "VOLUME") * 0.5f, py + ph - 86.0f);
        {
            const char* s = "VOLUME";
            for (i = 0; s[i]; i++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, s[i]);
        }

        {
            float barX = px + 40.0f;
            float barY = py + ph - 130.0f;
            float barW = pw - 80.0f;
            float barH = 18.0f;
            float fillW = barW * (somMutado ? 0.0f : volumeGlobal);
            char buf[16];
            int pct = somMutado ? 0 : (int)(volumeGlobal * 100.0f + 0.5f);

            glColor4f(0.15f, 0.20f, 0.30f, 0.90f);
            glBegin(GL_QUADS);
            glVertex2f(barX,barY); glVertex2f(barX+barW,barY);
            glVertex2f(barX+barW,barY+barH); glVertex2f(barX,barY+barH);
            glEnd();

            if (fillW > 0.0f) {
                glColor4f(0.20f, 0.75f, 0.90f, 0.95f);
                glBegin(GL_QUADS);
                glVertex2f(barX,barY); glVertex2f(barX+fillW,barY);
                glVertex2f(barX+fillW,barY+barH); glVertex2f(barX,barY+barH);
                glEnd();
            }

            glColor4f(0.30f, 0.70f, 0.90f, 0.80f);
            glLineWidth(1.5f);
            glBegin(GL_LINE_LOOP);
            glVertex2f(barX,barY); glVertex2f(barX+barW,barY);
            glVertex2f(barX+barW,barY+barH); glVertex2f(barX,barY+barH);
            glEnd();
            glLineWidth(1.0f);

            glColor3f(1.0f, 1.0f, 1.0f);
            glBegin(GL_QUADS);
            glVertex2f(barX+fillW-5.0f, barY-4.0f);
            glVertex2f(barX+fillW+5.0f, barY-4.0f);
            glVertex2f(barX+fillW+5.0f, barY+barH+4.0f);
            glVertex2f(barX+fillW-5.0f, barY+barH+4.0f);
            glEnd();

            sprintf(buf, "%d%%", pct);
            glColor3f(0.75f, 0.85f, 1.0f);
            glRasterPos2f(cx - medirTextoBitmapVirtual(GLUT_BITMAP_HELVETICA_12, buf) * 0.5f, barY - pixelsTelaParaVirtualY(12.0f));
            for (i = 0; buf[i]; i++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, buf[i]);

            pauseVolumeSliderRect = criarRetangulo(barX, barY - 4.0f, barW, barH + 8.0f);
        }

        desenharDivisorMenu(px + 20.0f, py + ph - 155.0f, pw - 40.0f, 0.20f, 0.60f, 0.75f);

        {
            float bx = cx - 130.0f;
            float by = py + ph - 210.0f;
            float bw = 260.0f;
            float bh = 44.0f;
            const char* muteLabel = somMutado ? "ATIVAR SOM" : "SILENCIAR";
            float mr = somMutado ? 0.90f : 0.95f;
            float mg = somMutado ? 0.35f : 0.75f;
            float mb = somMutado ? 0.35f : 0.20f;

            pauseMuteButton = desenhaBotaoPause(
                bx, by, bw, bh, muteLabel, mr, mg, mb, destaquePause == PAUSE_BUTTON_MUTE
            );
        }

        pauseBackButton = desenhaBotaoPause(
            cx - 130.0f, py + 30.0f, 260.0f, 44.0f,
            "< VOLTAR", 0.55f, 0.55f, 0.65f, destaquePause == PAUSE_BUTTON_BACK
        );
        return;
    }

    {
        float px = PAUSE_PX;
        float py = PAUSE_PY;
        float pw = PAUSE_PW;
        float ph = PAUSE_PH;
        float cx = px + pw * 0.5f;
        float bx = PBX;
        float bw = PBW;
        float bh = PBH;
        int len;
        int i;

        glColor4f(0.04f, 0.04f, 0.08f, 0.97f);
        glBegin(GL_QUADS);
        glVertex2f(px,py); glVertex2f(px+pw,py);
        glVertex2f(px+pw,py+ph); glVertex2f(px,py+ph);
        glEnd();

        glColor4f(0.20f * pulso, 0.82f * pulso, 0.45f * pulso, 0.90f);
        glLineWidth(2.5f);
        glBegin(GL_LINE_LOOP);
        glVertex2f(px,py); glVertex2f(px+pw,py);
        glVertex2f(px+pw,py+ph); glVertex2f(px,py+ph);
        glEnd();
        glLineWidth(1.0f);

        {
            float sz = 12.0f;
            glColor3f(0.20f * pulso, 0.82f * pulso, 0.45f * pulso);
            glLineWidth(2.0f);
            glBegin(GL_LINE_STRIP);
            glVertex2f(px,py+sz); glVertex2f(px,py); glVertex2f(px+sz,py);
            glEnd();
            glBegin(GL_LINE_STRIP);
            glVertex2f(px+pw-sz,py); glVertex2f(px+pw,py); glVertex2f(px+pw,py+sz);
            glEnd();
            glBegin(GL_LINE_STRIP);
            glVertex2f(px,py+ph-sz); glVertex2f(px,py+ph); glVertex2f(px+sz,py+ph);
            glEnd();
            glBegin(GL_LINE_STRIP);
            glVertex2f(px+pw-sz,py+ph); glVertex2f(px+pw,py+ph); glVertex2f(px+pw,py+ph-sz);
            glEnd();
            glLineWidth(1.0f);
        }

        glColor3f(1.0f * pulso, 0.88f * pulso, 0.20f * pulso);
        desenharEstrela(cx, py + ph - 28.0f, 10.0f, 4.5f);
        {
            const char* titulo = "PAUSADO";
            float escala = 0.22f;
            float tw = medirTextoStrokePtBr(GLUT_STROKE_ROMAN, titulo) * escala;
            glColor3f(0.05f, 0.22f, 0.10f);
            desenharTextoGrande(cx - tw * 0.5f + 2.0f, py + ph - 65.0f, titulo, escala);
            glColor3f(0.28f + 0.12f * pulso, 0.95f + 0.05f * pulso, 0.38f);
            desenharTextoGrande(cx - tw * 0.5f, py + ph - 63.0f, titulo, escala);
        }
        desenharDivisorMenu(px + 20.0f, py + ph - 78.0f, pw - 40.0f, 0.20f, 0.82f, 0.45f);

        pauseResumeButton = desenhaBotaoPause(
            bx, PBY0, bw, bh, "CONTINUAR",
            0.20f, 0.85f, 0.35f, destaquePause == PAUSE_BUTTON_RESUME
        );
        pauseRestartButton = desenhaBotaoPause(
            bx, PBY1, bw, bh, "REINICIAR",
            0.80f, 0.65f, 0.20f, destaquePause == PAUSE_BUTTON_RESTART
        );
        pauseMainMenuButton = desenhaBotaoPause(
            bx, PBY2, bw, bh, "MENU PRINCIPAL",
            0.90f, 0.78f, 0.15f, destaquePause == PAUSE_BUTTON_MAIN_MENU
        );
        pauseConfigButton = desenhaBotaoPause(
            bx, PBY3, bw, bh, "CONFIGURACOES",
            0.20f, 0.65f, 0.90f, destaquePause == PAUSE_BUTTON_CONFIG
        );
        pauseQuitButton = desenhaBotaoPause(
            bx, PBY4, bw, bh, "SAIR DO JOGO",
            0.90f, 0.18f, 0.18f, destaquePause == PAUSE_BUTTON_EXIT
        );

        glColor4f(0.45f, 0.55f, 0.45f, 0.60f);
        glRasterPos2f(cx - medirTextoBitmapVirtual(GLUT_BITMAP_HELVETICA_12, "S: Continuar  |  ESC: Menu") * 0.5f,
                      py + pixelsTelaParaVirtualY(12.0f));
        {
            const char* s = "S: Continuar  |  ESC: Menu";
            for (i = 0; s[i]; i++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, s[i]);
        }
    }
}


void desenharTelaVitoria(void) {
    int i;
    float t = (float)glutGet(GLUT_ELAPSED_TIME);
    float pulse = 0.78f + 0.22f * sinf(t * 0.0045f);
    int totalDeaths = mortesPorFase[1] + mortesPorFase[2];
    int totalStars = estrelasPorFase[1] + estrelasPorFase[2];
    Retangulo panel = criarRetangulo(125.0f, 82.0f, 850.0f, 495.0f);
    Retangulo leftCard = criarRetangulo(180.0f, 278.0f, 290.0f, 168.0f);
    Retangulo rightCard = criarRetangulo(630.0f, 278.0f, 290.0f, 168.0f);
    Retangulo footerCard = criarRetangulo(255.0f, 145.0f, 590.0f, 106.0f);
    char buf[128];
    float centerX = WIDTH / 2.0f;
    float leftCenterX = leftCard.x + leftCard.w * 0.5f;
    float rightCenterX = rightCard.x + rightCard.w * 0.5f;
    float footerCenterX = footerCard.x + footerCard.w * 0.5f;
    const char* scoreLabel = "Pontuacao:";
    float scoreLabelScale = 0.098f;
    float scoreLabelW = medirTextoStrokePtBr(GLUT_STROKE_ROMAN, scoreLabel) * scoreLabelScale;
    float starBlockW = 55.0f;
    float scoreGap = 10.0f;
    float scoreGroupW = scoreLabelW + scoreGap + starBlockW;
    float leftScoreLabelX = leftCenterX - scoreGroupW * 0.5f;
    float rightScoreLabelX = rightCenterX - scoreGroupW * 0.5f;
    float leftStarsX = leftScoreLabelX + scoreLabelW + scoreGap;
    float rightStarsX = rightScoreLabelX + scoreLabelW + scoreGap;
    float phaseTitleScale = 0.145f;
    float statScale = 0.106f;
    float footerTitleScale = 0.122f;
    float footerStatScale = 0.104f;
    float subtitleScale = 0.172f;
    const char* instruction = "Pressione S para jogar novamente, M para menu inicial, P para tirar print ou ESC para sair.";
    float instructionScale = 0.098f;
    float instructionMaxWidth = footerCard.w + 40.0f;
    float instructionStrokeW = medirTextoStrokePtBr(GLUT_STROKE_ROMAN, instruction);

    if (instructionStrokeW * instructionScale > instructionMaxWidth) {
        instructionScale = instructionMaxWidth / instructionStrokeW;
    }

    glBegin(GL_QUADS);
    glColor3f(0.03f,0.06f,0.14f); glVertex2f(0,HEIGHT);
    glColor3f(0.11f,0.18f,0.34f); glVertex2f(WIDTH,HEIGHT);
    glColor3f(0.03f,0.02f,0.09f); glVertex2f(WIDTH,0);
    glColor3f(0.01f,0.01f,0.05f); glVertex2f(0,0);
    glEnd();

    for (i = 0; i < 18; i++) {
        float sx = 50.0f + i * 58.0f + sinf(t * 0.0014f + i) * 10.0f;
        float sy = 470.0f + fmodf(t * 0.03f + i * 41.0f, 220.0f);
        float size = 3.0f + (i % 3);
        glColor4f(1.0f, 0.90f, 0.45f, 0.30f + 0.35f * pulse);
        glBegin(GL_QUADS);
        glVertex2f(sx-size,sy-size); glVertex2f(sx+size,sy-size);
        glVertex2f(sx+size,sy+size); glVertex2f(sx-size,sy+size);
        glEnd();
    }

    glColor4f(0.08f,0.12f,0.24f,0.92f);
    glBegin(GL_QUADS);
    glVertex2f(panel.x,panel.y); glVertex2f(panel.x+panel.w,panel.y);
    glVertex2f(panel.x+panel.w,panel.y+panel.h); glVertex2f(panel.x,panel.y+panel.h);
    glEnd();

    glColor4f(0.92f,0.78f,0.25f,0.95f);
    glLineWidth(4.0f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(panel.x,panel.y); glVertex2f(panel.x+panel.w,panel.y);
    glVertex2f(panel.x+panel.w,panel.y+panel.h); glVertex2f(panel.x,panel.y+panel.h);
    glEnd();
    glLineWidth(1.0f);

    glColor3f(1.0f,0.94f,0.62f);
    desenharTextoGrandeCentralizado(centerX, 598.0f, "PARABENS!", 0.38f);
    glColor3f(0.86f,0.93f,1.0f);
    desenharTextoGrandeCentralizado(centerX, 516.0f, "VOCE VENCEU", subtitleScale);

    glColor4f(0.12f,0.18f,0.32f,0.92f);
    glBegin(GL_QUADS);
    glVertex2f(leftCard.x,leftCard.y); glVertex2f(leftCard.x+leftCard.w,leftCard.y);
    glVertex2f(leftCard.x+leftCard.w,leftCard.y+leftCard.h); glVertex2f(leftCard.x,leftCard.y+leftCard.h);
    glVertex2f(rightCard.x,rightCard.y); glVertex2f(rightCard.x+rightCard.w,rightCard.y);
    glVertex2f(rightCard.x+rightCard.w,rightCard.y+rightCard.h); glVertex2f(rightCard.x,rightCard.y+rightCard.h);
    glVertex2f(footerCard.x,footerCard.y); glVertex2f(footerCard.x+footerCard.w,footerCard.y);
    glVertex2f(footerCard.x+footerCard.w,footerCard.y+footerCard.h); glVertex2f(footerCard.x,footerCard.y+footerCard.h);
    glEnd();

    glColor3f(0.95f,0.78f,0.25f);
    glLineWidth(2.5f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(leftCard.x,leftCard.y); glVertex2f(leftCard.x+leftCard.w,leftCard.y);
    glVertex2f(leftCard.x+leftCard.w,leftCard.y+leftCard.h); glVertex2f(leftCard.x,leftCard.y+leftCard.h);
    glEnd();
    glBegin(GL_LINE_LOOP);
    glVertex2f(rightCard.x,rightCard.y); glVertex2f(rightCard.x+rightCard.w,rightCard.y);
    glVertex2f(rightCard.x+rightCard.w,rightCard.y+rightCard.h); glVertex2f(rightCard.x,rightCard.y+rightCard.h);
    glEnd();
    glBegin(GL_LINE_LOOP);
    glVertex2f(footerCard.x,footerCard.y); glVertex2f(footerCard.x+footerCard.w,footerCard.y);
    glVertex2f(footerCard.x+footerCard.w,footerCard.y+footerCard.h); glVertex2f(footerCard.x,footerCard.y+footerCard.h);
    glEnd();
    glLineWidth(1.0f);

    glColor3f(0.96f,0.92f,0.76f);
    desenharTextoGrandeCentralizado(leftCenterX, 418.0f, "FASE 1", phaseTitleScale);
    desenharTextoGrandeCentralizado(rightCenterX, 418.0f, "FASE 2", phaseTitleScale);

    glColor3f(0.95f,0.96f,0.98f);
    desenharTextoGrandeCentralizado(leftScoreLabelX + (scoreLabelW * 0.5f), 360.0f, scoreLabel, scoreLabelScale);
    desenharTextoGrandeCentralizado(rightScoreLabelX + (scoreLabelW * 0.5f), 360.0f, scoreLabel, scoreLabelScale);
    desenharEstrelasHud(leftStarsX, 360.0f, 3, estrelasPorFase[1]);
    desenharEstrelasHud(rightStarsX, 360.0f, 3, estrelasPorFase[2]);

    sprintf(buf, "Mortes: %d", mortesPorFase[1]);
    glColor3f(0.97f,0.97f,1.0f);
    desenharTextoGrandeCentralizado(leftCenterX, 319.0f, buf, statScale);

    sprintf(buf, "Mortes: %d", mortesPorFase[2]);
    glColor3f(0.97f,0.97f,1.0f);
    desenharTextoGrandeCentralizado(rightCenterX, 319.0f, buf, statScale);

    glColor3f(1.0f,0.92f,0.76f);
    desenharTextoGrandeCentralizado(footerCenterX, 224.0f, "RESUMO FINAL", footerTitleScale);
    sprintf(buf, "Estrelas totais: %d / 6", totalStars);
    glColor3f(0.98f,0.98f,0.92f);
    desenharTextoGrandeCentralizado(footerCard.x + footerCard.w * 0.28f, 186.0f, buf, footerStatScale);
    sprintf(buf, "Mortes totais: %d", totalDeaths);
    desenharTextoGrandeCentralizado(footerCard.x + footerCard.w * 0.73f, 186.0f, buf, footerStatScale);

    glColor3f(1.0f,0.86f + 0.10f * pulse,0.70f);
    desenharTextoGrandeCentralizado(footerCenterX, footerCard.y - 28.0f, instruction, instructionScale);
}


void desenharTelaGameOver(void) {
    int i;
    float t = (float)glutGet(GLUT_ELAPSED_TIME);
    float pulse = 0.72f + 0.28f * sinf(t * 0.0045f);
    int totalDeaths = mortesPorFase[1] + mortesPorFase[2];
    int totalStars = estrelasPorFase[1] + estrelasPorFase[2];
    Retangulo panel = criarRetangulo(125.0f, 82.0f, 850.0f, 495.0f);
    Retangulo leftCard = criarRetangulo(180.0f, 278.0f, 290.0f, 168.0f);
    Retangulo rightCard = criarRetangulo(630.0f, 278.0f, 290.0f, 168.0f);
    Retangulo footerCard = criarRetangulo(255.0f, 145.0f, 590.0f, 106.0f);
    char buf[128];
    float centerX = WIDTH / 2.0f;
    float leftCenterX = leftCard.x + leftCard.w * 0.5f;
    float rightCenterX = rightCard.x + rightCard.w * 0.5f;
    float footerCenterX = footerCard.x + footerCard.w * 0.5f;
    const char* scoreLabel = "Pontuacao:";
    float scoreLabelScale = 0.098f;
    float scoreLabelW = medirTextoStrokePtBr(GLUT_STROKE_ROMAN, scoreLabel) * scoreLabelScale;
    float starBlockW = 55.0f;
    float scoreGap = 10.0f;
    float scoreGroupW = scoreLabelW + scoreGap + starBlockW;
    float leftScoreLabelX = leftCenterX - scoreGroupW * 0.5f;
    float rightScoreLabelX = rightCenterX - scoreGroupW * 0.5f;
    float leftStarsX = leftScoreLabelX + scoreLabelW + scoreGap;
    float rightStarsX = rightScoreLabelX + scoreLabelW + scoreGap;
    float phaseTitleScale = 0.145f;
    float statScale = 0.106f;
    float footerTitleScale = 0.122f;
    float footerStatScale = 0.104f;
    float retryScale = 0.172f;
    const char* instruction = "Pressione S para tentar novamente, M para menu inicial, P para tirar print ou ESC para sair.";
    float instructionScale = 0.098f;
    float instructionMaxWidth = footerCard.w + 40.0f;
    float instructionStrokeW = medirTextoStrokePtBr(GLUT_STROKE_ROMAN, instruction);

    if (instructionStrokeW * instructionScale > instructionMaxWidth) {
        instructionScale = instructionMaxWidth / instructionStrokeW;
    }

    glBegin(GL_QUADS);
    glColor3f(0.10f,0.02f,0.04f); glVertex2f(0,HEIGHT);
    glColor3f(0.24f,0.06f,0.08f); glVertex2f(WIDTH,HEIGHT);
    glColor3f(0.04f,0.02f,0.06f); glVertex2f(WIDTH,0);
    glColor3f(0.02f,0.01f,0.03f); glVertex2f(0,0);
    glEnd();

    for (i = 0; i < 18; i++) {
        float sx = 55.0f + i * 58.0f + sinf(t * 0.0016f + i) * 12.0f;
        float sy = 450.0f + fmodf(t * 0.025f + i * 37.0f, 220.0f);
        float size = 3.0f + (i % 3);
        glColor4f(1.0f, 0.22f, 0.16f, 0.20f + 0.30f * pulse);
        glBegin(GL_QUADS);
        glVertex2f(sx-size,sy-size); glVertex2f(sx+size,sy-size);
        glVertex2f(sx+size,sy+size); glVertex2f(sx-size,sy+size);
        glEnd();
    }

    glColor4f(0.14f,0.08f,0.14f,0.92f);
    glBegin(GL_QUADS);
    glVertex2f(panel.x,panel.y); glVertex2f(panel.x+panel.w,panel.y);
    glVertex2f(panel.x+panel.w,panel.y+panel.h); glVertex2f(panel.x,panel.y+panel.h);
    glEnd();

    glColor4f(0.95f,0.28f,0.20f,0.95f);
    glLineWidth(3.5f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(panel.x,panel.y); glVertex2f(panel.x+panel.w,panel.y);
    glVertex2f(panel.x+panel.w,panel.y+panel.h); glVertex2f(panel.x,panel.y+panel.h);
    glEnd();
    glLineWidth(1.0f);

    glColor3f(1.0f,0.82f,0.78f);
    desenharTextoGrandeCentralizado(centerX, 598.0f, "FIM DE JOGO", 0.38f);
    glColor3f(0.96f,0.97f,1.0f);
    desenharTextoGrandeCentralizado(centerX, 516.0f, "TENTE NOVAMENTE", retryScale);

    glColor4f(0.20f,0.12f,0.20f,0.92f);
    glBegin(GL_QUADS);
    glVertex2f(leftCard.x,leftCard.y); glVertex2f(leftCard.x+leftCard.w,leftCard.y);
    glVertex2f(leftCard.x+leftCard.w,leftCard.y+leftCard.h); glVertex2f(leftCard.x,leftCard.y+leftCard.h);
    glVertex2f(rightCard.x,rightCard.y); glVertex2f(rightCard.x+rightCard.w,rightCard.y);
    glVertex2f(rightCard.x+rightCard.w,rightCard.y+rightCard.h); glVertex2f(rightCard.x,rightCard.y+rightCard.h);
    glVertex2f(footerCard.x,footerCard.y); glVertex2f(footerCard.x+footerCard.w,footerCard.y);
    glVertex2f(footerCard.x+footerCard.w,footerCard.y+footerCard.h); glVertex2f(footerCard.x,footerCard.y+footerCard.h);
    glEnd();

    glColor3f(0.95f,0.32f,0.22f);
    glLineWidth(2.5f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(leftCard.x,leftCard.y); glVertex2f(leftCard.x+leftCard.w,leftCard.y);
    glVertex2f(leftCard.x+leftCard.w,leftCard.y+leftCard.h); glVertex2f(leftCard.x,leftCard.y+leftCard.h);
    glEnd();
    glBegin(GL_LINE_LOOP);
    glVertex2f(rightCard.x,rightCard.y); glVertex2f(rightCard.x+rightCard.w,rightCard.y);
    glVertex2f(rightCard.x+rightCard.w,rightCard.y+rightCard.h); glVertex2f(rightCard.x,rightCard.y+rightCard.h);
    glEnd();
    glBegin(GL_LINE_LOOP);
    glVertex2f(footerCard.x,footerCard.y); glVertex2f(footerCard.x+footerCard.w,footerCard.y);
    glVertex2f(footerCard.x+footerCard.w,footerCard.y+footerCard.h); glVertex2f(footerCard.x,footerCard.y+footerCard.h);
    glEnd();
    glLineWidth(1.0f);

    glColor3f(1.0f,0.86f,0.78f);
    desenharTextoGrandeCentralizado(leftCenterX, 418.0f, "FASE 1", phaseTitleScale);
    desenharTextoGrandeCentralizado(rightCenterX, 418.0f, "FASE 2", phaseTitleScale);

    glColor3f(0.96f,0.96f,0.99f);
    desenharTextoGrandeCentralizado(leftScoreLabelX + (scoreLabelW * 0.5f), 360.0f, scoreLabel, scoreLabelScale);
    desenharTextoGrandeCentralizado(rightScoreLabelX + (scoreLabelW * 0.5f), 360.0f, scoreLabel, scoreLabelScale);
    desenharEstrelasHud(leftStarsX, 360.0f, 3, estrelasPorFase[1]);
    desenharEstrelasHud(rightStarsX, 360.0f, 3, estrelasPorFase[2]);

    sprintf(buf, "Mortes: %d", mortesPorFase[1]);
    glColor3f(0.97f,0.97f,1.0f);
    desenharTextoGrandeCentralizado(leftCenterX, 319.0f, buf, statScale);

    sprintf(buf, "Mortes: %d", mortesPorFase[2]);
    glColor3f(0.97f,0.97f,1.0f);
    desenharTextoGrandeCentralizado(rightCenterX, 319.0f, buf, statScale);

    glColor3f(1.0f,0.76f,0.66f);
    desenharTextoGrandeCentralizado(footerCenterX, 224.0f, "RESUMO FINAL", footerTitleScale);
    sprintf(buf, "Estrelas totais: %d / 6", totalStars);
    glColor3f(0.98f,0.98f,0.92f);
    desenharTextoGrandeCentralizado(footerCard.x + footerCard.w * 0.28f, 186.0f, buf, footerStatScale);
    sprintf(buf, "Mortes totais: %d", totalDeaths);
    desenharTextoGrandeCentralizado(footerCard.x + footerCard.w * 0.73f, 186.0f, buf, footerStatScale);

    glColor3f(1.0f, 0.78f + 0.12f * pulse, 0.72f);
    desenharTextoGrandeCentralizado(footerCenterX, footerCard.y - 28.0f, instruction, instructionScale);
}

void moverMouse(int x, int y) {
    int winW = glutGet(GLUT_WINDOW_WIDTH);
    int winH = glutGet(GLUT_WINDOW_HEIGHT);
    float gx;
    float gy;

    if ((estadoAtual != MENU && estadoAtual != PAUSADO) || winW <= 0 || winH <= 0) {
        arrastandoVolume = false;
        arrastandoVolumeMenu = false;
        arrasteVolumeAlterado = false;
        destaqueMenu = MENU_BUTTON_NONE;
        destaquePause = PAUSE_BUTTON_NONE;
        return;
    }

    gx = (float)x * (float)WIDTH / (float)winW;
    gy = (float)HEIGHT - ((float)y * (float)HEIGHT / (float)winH);

    if (arrastandoVolumeMenu && estadoAtual == MENU && menuConfiguracaoSom) {
        atualizarVolumeMenu(gx);
        destaqueMenu = MENU_BUTTON_SLIDER;
        glutPostRedisplay();
        return;
    }

    if (arrastandoVolume && estadoAtual == PAUSADO && pauseConfiguracaoSom) {
        atualizarVolumePause(gx);
        destaquePause = PAUSE_BUTTON_SLIDER;
        glutPostRedisplay();
        return;
    }

    if (estadoAtual == MENU) {
        destaqueMenu = botaoMenuEm(gx, gy);
        destaquePause = PAUSE_BUTTON_NONE;
    } else {
        destaquePause = botaoPauseEm(gx, gy);
        destaqueMenu = MENU_BUTTON_NONE;
    }

    glutPostRedisplay();
}

void cliqueMouse(int button, int state, int x, int y) {
    int winW = glutGet(GLUT_WINDOW_WIDTH);
    int winH = glutGet(GLUT_WINDOW_HEIGHT);
    float gx;
    float gy;
    int hit;

    if (winW <= 0 || winH <= 0) return;

    gx = (float)x * (float)WIDTH / (float)winW;
    gy = (float)HEIGHT - ((float)y * (float)HEIGHT / (float)winH);

    if (button == GLUT_LEFT_BUTTON && state == GLUT_UP) {
        if ((arrastandoVolume || arrastandoVolumeMenu) && arrasteVolumeAlterado) {
            registrarHistorico(arrastandoVolumeMenu ? "Volume alterado pelo menu" : "Volume alterado no pause");
        }
        arrastandoVolume = false;
        arrastandoVolumeMenu = false;
        arrasteVolumeAlterado = false;
        glutPostRedisplay();
        return;
    }

    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) return;

    if (estadoAtual == MENU) {
        if (menuCreditos) {
            menuCreditos = false;
            glutPostRedisplay();
            return;
        }

        if (menuConfiguracaoSom) {
            hit = botaoMenuEm(gx, gy);
            if (hit == MENU_BUTTON_SLIDER) {
                atualizarVolumeMenu(gx);
                arrastandoVolumeMenu = true;
                arrasteVolumeAlterado = true;
            } else if (hit == MENU_BUTTON_MUTE) {
                somMutado = !somMutado;
                aplicarVolumeAudio();
            } else if (hit == MENU_BUTTON_BACK) {
                menuConfiguracaoSom = false;
            }
            glutPostRedisplay();
            return;
        }

        hit = botaoMenuEm(gx, gy);
        if (hit == MENU_BUTTON_PLAY) {
            iniciarNovoJogo("Jogo iniciado pelo mouse (MENU)");
        } else if (hit == MENU_BUTTON_GALLERY) {
            abrirPastaCapturas();
        } else if (hit == MENU_BUTTON_CONFIG) {
            menuConfiguracaoSom = true;
        } else if (hit == MENU_BUTTON_CREDITS) {
            menuCreditos = true;
        } else if (hit == MENU_BUTTON_EXIT) {
            soundStopAll();
            exit(0);
        }
    } else if (estadoAtual == PAUSADO) {
        if (pauseConfiguracaoSom) {
            hit = botaoPauseEm(gx, gy);
            if (hit == PAUSE_BUTTON_SLIDER) {
                atualizarVolumePause(gx);
                arrastandoVolume = true;
                arrasteVolumeAlterado = true;
            } else if (hit == PAUSE_BUTTON_MUTE) {
                somMutado = !somMutado;
                aplicarVolumeAudio();
            } else if (hit == PAUSE_BUTTON_BACK) {
                pauseConfiguracaoSom = false;
            }
            glutPostRedisplay();
            return;
        }

        hit = botaoPauseEm(gx, gy);
        if (hit == PAUSE_BUTTON_RESUME) {
            estadoAtual = JOGANDO;
            registrarHistorico("Jogo retomado por clique (CONTINUAR)");
        } else if (hit == PAUSE_BUTTON_RESTART) {
            iniciarNovoJogo("Jogo reiniciado pelo pause");
        } else if (hit == PAUSE_BUTTON_MAIN_MENU) {
            voltarAoMenuPrincipal();
        } else if (hit == PAUSE_BUTTON_CONFIG) {
            pauseConfiguracaoSom = true;
        } else if (hit == PAUSE_BUTTON_EXIT) {
            soundStopAll();
            exit(0);
        }
    }

    glutPostRedisplay();
}

bool menuProcessarTecla(unsigned char k) {
    unsigned char normalized = (unsigned char)tolower(k);

    if (normalized == 's' && estadoAtual == MENU) {
        iniciarNovoJogo("Jogo iniciado pelo teclado (MENU)");
        return true;
    }

    if (k != 27) return false;

    if (estadoAtual == MENU) {
        if (menuConfiguracaoSom) {
            menuConfiguracaoSom = false;
            glutPostRedisplay();
            return true;
        }
        if (menuCreditos) {
            menuCreditos = false;
            glutPostRedisplay();
            return true;
        }

        soundStopAll();
        exit(0);
    }

    if (estadoAtual == PAUSADO && pauseConfiguracaoSom) {
        pauseConfiguracaoSom = false;
        arrastandoVolume = false;
        arrasteVolumeAlterado = false;
        destaquePause = PAUSE_BUTTON_NONE;
        glutPostRedisplay();
        return true;
    }

    voltarAoMenuPrincipal();
    glutPostRedisplay();
    return true;
}
