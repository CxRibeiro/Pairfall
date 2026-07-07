#include <GL/glut.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <ctype.h>
#include <direct.h>
#include <time.h>
#include <windows.h>
#include <shellapi.h>
#include "anim.h"
#include "menus.h"
#include "sound.h"



#ifndef GL_MULTISAMPLE

#define GL_MULTISAMPLE 0x809D
#endif


#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"




#define WIDTH  1100
#define HEIGHT  650


#define GRAVITY -0.5f
#define SPEED 4.0f
#define JUMP_BASE 10.0f
#define JUMP_BOOST_FORCE 22.0f
#define PLAYER_HITBOX_INSET_X 8.0f


typedef enum { MENU, INICIANDO, JOGANDO, PAUSADO, VITORIA, FIM_DE_JOGO } EstadoJogo;


typedef struct { float x, y, w, h; } Retangulo;


typedef struct {
    float x, y, vx, vy; 
    int w, h;           
    bool onGround;      
    bool facingRight;   
    bool hasJumpBoost;  
} Jogador;


EstadoJogo estadoAtual = MENU;      
Jogador p1, p2;                     
int fase = 1;                       
Retangulo chao_inicio, chao_fim;    
Retangulo lua_armadilha, item_super_pulo;
Retangulo Sol;
bool jumpItemCollected = false;     
bool teclas[256], teclas_especiais[256]; 
GLuint texPlayer1, texPlayer2, texItemSuperPulo; 
bool telaCheia = false;             
float faseFlutuacaoSuperPulo = 0.0f;
int contadorInicio = 3;             
int contadorFrames = 0;             
int mortesNestaFase = 0;            
int estrelasNestaFase = 3;          
int contadorCapturas = 1;           
bool p1Concluiu = false;            
bool p2Concluiu = false;            
AnimPlayer p1Anim, p2Anim;          
int mortesPorFase[3] = {0, 0, 0};   
int estrelasPorFase[3] = {0, 0, 0}; 


typedef struct {
    float x, y, w, h; 
    float vx, vy;     
    bool onGround;    
} Caixa;


#define STROKE_ASCENT 80.0f
#define STROKE_DESCENT 20.0f


void desenharTexto(float x, float y, const char* text);
void desenharTextoGrande(float x, float y, const char* text, float scale);
void desenharTextoGrandeCentralizado(float x, float y, const char* text, float scale);
void desenharTituloMenuPrincipal(float x, float y);
void desenharEstrela(float cx, float cy, float outerR, float innerR);
void desenharEstrelasHud(float x, float y, int total, int filled);
void desenharEstrelasCeuFase1(void);
void desenharCeuTemploFase2(void);
void desenharSol(float cx, float cy, float radius);
void desenharNuvem(float x, float y, float scale);
void desenharPiramideDeserto(float baseX, float baseY, float baseW, float peakH, float shade);
void desenharPalmeira(float x, float y, float trunkH, float lean, float scale);
void desenharGramaDeserto(float x, float y, float scale);
void desenharRetangulo(Retangulo r, float rC, float gC, float bC);
void desenharEspinhos(Retangulo r, int count);
void desenharPlataformaPedra(Retangulo r, float baseR, float baseG, float baseB);
void desenharBotao(Retangulo r);
void desenharSerra(Retangulo r);
void desenharCaixa(Caixa b);
void desenharBolaPendulo(void);
void desenharReliquiaTemplo(Retangulo r);
void desenharItemSuperPuloAnimado(Retangulo r);
void desenharTelaMenu(void);
void desenharBotaoMenu(Retangulo r, const char* label, bool selected, bool primary);
void desenharTextoCentralizado(float x, float y, const char* text);
void desenharControleVolume(Retangulo r, bool selected);
void obterLayoutVolume(Retangulo r, Retangulo* barRect, float* valueCenterX);
void atualizarVolumeAtivo(float gx);
void desenharSobreposicaoPause(void);
void desenharBotaoTextoPause(Retangulo r, const char* label, bool selected);
void desenharTelaVitoria(void);
void desenharTelaGameOver(void);
void carregarFase(int lvl);
void aoMorrerJogador(void);
void salvarCaptura(void);
void registrarHistorico(const char* event);
void resetarEstatisticasPartida(void);
void salvarResultadosFaseAtual(void);
void iniciarNovoJogo(const char* event);
void abrirPastaCapturas(void);
bool colide(Retangulo a, Retangulo b);
void atualizarCaixa(Caixa* b);
int botaoMenuEm(float x, float y);
int botaoPauseEm(float x, float y);
void sincronizarAudioPorEstado(void);
void voltarAoMenuPrincipal(void);
void cliqueMouse(int button, int state, int x, int y);
void moverMouse(int x, int y);


Retangulo criarRetangulo(float x, float y, float w, float h) {
    Retangulo r; r.x=x; r.y=y; r.w=w; r.h=h; return r;
}


Retangulo obterHitboxJogador(const Jogador* p) {
    float hitboxW = (float)p->w - PLAYER_HITBOX_INSET_X * 2.0f;
    if (hitboxW < 4.0f) hitboxW = 4.0f;
    return criarRetangulo(p->x + PLAYER_HITBOX_INSET_X, p->y, hitboxW, (float)p->h);
}


void resetarEstatisticasPartida(void) {
    int i;
    mortesNestaFase = 0;
    estrelasNestaFase = 3;
    for (i = 0; i < 3; i++) {
        mortesPorFase[i] = 0;
        estrelasPorFase[i] = 0;
    }
}


void salvarResultadosFaseAtual(void) {
    if (fase >= 1 && fase <= 2) {
        mortesPorFase[fase] = mortesNestaFase;
        estrelasPorFase[fase] = estrelasNestaFase;
    }
}


void proximaFase() {
    salvarResultadosFaseAtual();
    if (fase >= 2) {
        soundStopAll();
        estadoAtual = VITORIA;
        soundPlay(SOUND_VICTORY);
        registrarHistorico("Jogo concluído");
        return;
    }
    carregarFase(fase + 1);
}


void atualizarAnimacaoJogador(AnimPlayer* anim, Jogador* p) {
    int dir = p->facingRight ? 1 : -1;
    animUpdate(anim, 1.0f / 60.0f, p->vx, p->vy, p->onGround ? 1 : 0, dir);
}


void sincronizarAudioPorEstado(void) {
    if (estadoAtual == MENU) {
        soundPlayLoop(SOUND_START);
    } else {
        soundStopLoop(SOUND_START);
    }

    if (estadoAtual == INICIANDO || estadoAtual == JOGANDO) {
        if (fase == 1) {
            soundPlayLoop(SOUND_MAP1);
            soundStopLoop(SOUND_MAP2);
        } else if (fase == 2) {
            soundPlayLoop(SOUND_MAP2);
            soundStopLoop(SOUND_MAP1);
        } else {
            soundStopLoop(SOUND_MAP1);
            soundStopLoop(SOUND_MAP2);
        }
    } else {
        soundStopLoop(SOUND_MAP1);
        soundStopLoop(SOUND_MAP2);
    }

    if (estadoAtual != JOGANDO || fase != 2) {
        soundStopLoop(SOUND_SAW);
    }
}




Retangulo plataforma_central; 
Retangulo fosso_espinhos;     


static void configurarMapa1(void) {
    chao_inicio = criarRetangulo(0, 200, 380, 40);
    chao_fim = criarRetangulo(720, 200, 380, 40);
    plataforma_central = criarRetangulo(475, 370, 140, 15);
    item_super_pulo = criarRetangulo(510, 390, 30, 30);
    lua_armadilha = criarRetangulo(820, 510, 60, 60);
    fosso_espinhos = criarRetangulo(380, 0, 340, 130);
    p1.x = 5;  p1.y = 240;
    p2.x = 60; p2.y = 240;
}


static void desenharMapa1(void) {
    desenharRetangulo(plataforma_central, 0.45f, 0.45f, 0.50f);
    desenharEspinhos(fosso_espinhos, 8);
}




#define SAW_UP_Y   700.0f
#define SAW_DOWN_Y 280.0f   
#define SAW_W       60.0f
#define SAW_X      520.0f

#define SAW_TRIGGER_DIST 120.0f   
#define SAW_RELEASE_DIST 145.0f


Caixa caixaEmpurravel;         
Retangulo botaoPressao;        
bool botaoPressionado = false; 
Retangulo retanguloSerra;      
float anguloSerra = 0.0f;      
float posYSerra = 600.0f;      
float alvoYSerra = 600.0f;     
bool serraAtivadaPorProximidade = false; 
Retangulo chaoFosso;           
bool fossoVisivel = true;      
bool fossoAcionado = false;    
float anguloBola = 0.0f;       
float velAngularBola = 0.03f;  
float pivoBolaX = 400.0f;      
float pivoBolaY = 600.0f;      
float comprimentoCordaBola = 120.0f; 
float raioBola = 22.0f;        
float anguloMaxBola = 1.2f;    
Retangulo plataformaSuperior2; 


static void configurarMapa2(void) {
    chao_inicio = criarRetangulo(0, 250, 600, 30);
    chao_fim = criarRetangulo(700, 250, 400, 30);
    plataformaSuperior2 = criarRetangulo(0, 470, 1100, 20);

    caixaEmpurravel.x = 330; caixaEmpurravel.y = 280;
    caixaEmpurravel.w = 40;  caixaEmpurravel.h = 40;
    caixaEmpurravel.vx = 0;  caixaEmpurravel.vy = 0;
    caixaEmpurravel.onGround = false;

    botaoPressao = criarRetangulo(170, 281, 50, 8);
    posYSerra = SAW_UP_Y;
    alvoYSerra = SAW_UP_Y;
    serraAtivadaPorProximidade = false;
    retanguloSerra = criarRetangulo(SAW_X, posYSerra, SAW_W, SAW_W);
    chaoFosso = criarRetangulo(600, 250, 100, 30);
    fossoVisivel = true;
    fossoAcionado = false;

    pivoBolaX = 920.0f;
    pivoBolaY = plataformaSuperior2.y - 2.0f;
    comprimentoCordaBola = 158.0f;
    raioBola = 22.0f;
    anguloBola = 0.0f;
    velAngularBola = 0.02f;

    item_super_pulo = criarRetangulo(-500, -500, 0, 0);
    jumpItemCollected = true;
    Sol = criarRetangulo(-500, -500, 0, 0);
    fosso_espinhos = criarRetangulo(-500, -500, 1, 1);
    p1.x = 5;  p1.y = 300;
    p2.x = 60; p2.y = 300;
}


static void atualizarMapa2(void) {
    Retangulo p1Rect = obterHitboxJogador(&p1);
    Retangulo p2Rect = obterHitboxJogador(&p2);

    anguloSerra += (posYSerra < SAW_UP_Y - 20) ? 6.0f : 1.5f;

    {
        float sawCX = SAW_X + SAW_W / 2.0f;
        bool p1Near = !botaoPressionado
            && (p1Rect.x + p1Rect.w > sawCX - SAW_TRIGGER_DIST)
            && (p1Rect.x < sawCX + SAW_TRIGGER_DIST);
        bool p2Near = !botaoPressionado
            && (p2Rect.x + p2Rect.w > sawCX - SAW_TRIGGER_DIST)
            && (p2Rect.x < sawCX + SAW_TRIGGER_DIST);
        bool p1StillNear = !botaoPressionado
            && (p1Rect.x + p1Rect.w > sawCX - SAW_RELEASE_DIST)
            && (p1Rect.x < sawCX + SAW_RELEASE_DIST);
        bool p2StillNear = !botaoPressionado
            && (p2Rect.x + p2Rect.w > sawCX - SAW_RELEASE_DIST)
            && (p2Rect.x < sawCX + SAW_RELEASE_DIST);

        if (botaoPressionado) {
            serraAtivadaPorProximidade = false;
        } else if (serraAtivadaPorProximidade) {
            serraAtivadaPorProximidade = p1StillNear || p2StillNear;
        } else {
            serraAtivadaPorProximidade = p1Near || p2Near;
        }

        alvoYSerra = serraAtivadaPorProximidade ? SAW_DOWN_Y : SAW_UP_Y;
        if (alvoYSerra == SAW_DOWN_Y) soundPlayLoop(SOUND_SAW);
        else soundStopLoop(SOUND_SAW);
    }

    {
        float diff = alvoYSerra - posYSerra;
        float gt;
        posYSerra += diff * 0.07f;
        gt = chao_inicio.y + chao_inicio.h;
        if (!botaoPressionado && posYSerra < gt - SAW_W + 5) posYSerra = gt - SAW_W + 5;
    }
    retanguloSerra = criarRetangulo(SAW_X, posYSerra, SAW_W, SAW_W);

    anguloBola += velAngularBola;
    {
        float touchCos = (pivoBolaY + raioBola - plataformaSuperior2.y) / comprimentoCordaBola;
        float maxAngleLvl2;
        if (touchCos < -1.0f) touchCos = -1.0f;
        if (touchCos > 1.0f) touchCos = 1.0f;
        maxAngleLvl2 = acosf(touchCos);
        if (anguloBola > maxAngleLvl2) velAngularBola = -fabs(velAngularBola);
        if (anguloBola < -maxAngleLvl2) velAngularBola = fabs(velAngularBola);
    }

    atualizarCaixa(&caixaEmpurravel);
    {
        Retangulo br = criarRetangulo(caixaEmpurravel.x, caixaEmpurravel.y, caixaEmpurravel.w, caixaEmpurravel.h);
        botaoPressionado = colide(br, botaoPressao);
    }

    if (!fossoAcionado) {
        float pitTop = chaoFosso.y + chaoFosso.h;
        bool p1OnPit = p1.onGround
            && (p1Rect.x + p1Rect.w > chaoFosso.x + 5) && (p1Rect.x < chaoFosso.x + chaoFosso.w - 5)
            && (p1.y <= pitTop + 4.0f) && (p1.y >= pitTop - 8.0f);
        bool p2OnPit = p2.onGround
            && (p2Rect.x + p2Rect.w > chaoFosso.x + 5) && (p2Rect.x < chaoFosso.x + chaoFosso.w - 5)
            && (p2.y <= pitTop + 4.0f) && (p2.y >= pitTop - 8.0f);
        if (p1OnPit || p2OnPit) {
            fossoAcionado = true;
            fossoVisivel = false;
        }
    }
}


static void desenharMapa2(void) {
    desenharPlataformaPedra(plataformaSuperior2, 0.47f, 0.31f, 0.19f);

    if (fossoVisivel) {
        desenharPlataformaPedra(chaoFosso, 0.50f, 0.34f, 0.20f);
    }

    desenharBotao(botaoPressao);
    desenharSerra(retanguloSerra);
    desenharCaixa(caixaEmpurravel);
    desenharBolaPendulo();
}


void carregarFase(int lvl) {
    int prevLevel = fase; 
    soundStopAll();
    fase = lvl;
    jumpItemCollected = false;
    if (lvl != prevLevel) {
        mortesNestaFase = 0;
        estrelasNestaFase  = 3;
        {
            
            char msg[96];
            sprintf(msg, "Mudança de fase: %d -> %d", prevLevel, lvl);
            registrarHistorico(msg);
        }
    }
    p1Concluiu = false;
    p2Concluiu = false;

    p1.w = 50; p1.h = 50;
    p2.w = 50; p2.h = 50;
    p1.vx = 0; p1.vy = 0;
    p2.vx = 0; p2.vy = 0;
    p1.onGround = p2.onGround = false;
    p1.hasJumpBoost = p2.hasJumpBoost = false;
    p1.facingRight = true;
    p2.facingRight = true;
    animSetup(&p1Anim);
    animSetup(&p2Anim);

    fosso_espinhos = criarRetangulo(-100,-100,0,0);
    lua_armadilha = criarRetangulo(-100,-100,0,0);

    
    botaoPressionado = false;
    fossoVisivel    = true;
    fossoAcionado  = false;
    anguloSerra      = 0.0f;
    anguloBola     = 0.4f;
    velAngularBola    = 0.025f;
    faseFlutuacaoSuperPulo = 0.0f;

    if (lvl == 1) {
        configurarMapa1();
    } else if (lvl == 2) {
        configurarMapa2();
    } else {
        fase = 1;
        carregarFase(1);
    }
}


GLuint loadTexture(const char* path) {
    int w, h, ch;         
    unsigned char* data;  
    GLuint tex;           
    
    stbi_set_flip_vertically_on_load(1);
    data = stbi_load(path, &w, &h, &ch, 0);
    if (!data) return 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, ch==4?GL_RGBA:GL_RGB, GL_UNSIGNED_BYTE, data);
    stbi_image_free(data);
    return tex;
}






void desenharRetangulo(Retangulo r, float rC, float gC, float bC) {
    glColor3f(rC,gC,bC);
    glBegin(GL_QUADS);
    glVertex2f(r.x,r.y);           glVertex2f(r.x+r.w,r.y);
    glVertex2f(r.x+r.w,r.y+r.h);  glVertex2f(r.x,r.y+r.h);
    glEnd();
}


void desenharEspinhos(Retangulo r, int count) {
    int i; float sw = r.w/count;
    glColor3f(1.0f,0.2f,0.2f);
    for (i=0;i<count;i++) {
        glBegin(GL_TRIANGLES);
        glVertex2f(r.x+i*sw, r.y);
        glVertex2f(r.x+i*sw+sw, r.y);
        glVertex2f(r.x+i*sw+sw/2.0f, r.y+r.h);
        glEnd();
    }
}


void desenharSerra(Retangulo r) {
    int i;
    float cx=r.x+r.w/2.0f, cy=r.y+r.h/2.0f, radius=r.w/2.0f;
    int teeth=10; 

    glColor3f(fase==2 ? 0.45f : 0.6f, fase==2 ? 0.27f : 0.5f, fase==2 ? 0.14f : 0.35f);
    glLineWidth(3.0f);
    glBegin(GL_LINES);
    glVertex2f(cx,(float)HEIGHT); glVertex2f(cx,r.y+r.h);
    glEnd();
    glLineWidth(1.0f);

    if (r.y+r.h+12<0) return;
    glPushMatrix();
    glTranslatef(cx,cy,0);
    glRotatef(anguloSerra,0,0,1);

    glColor3f(fase==2 ? 0.72f : 0.78f, fase==2 ? 0.72f : 0.78f, fase==2 ? 0.74f : 0.78f);
    for (i=0;i<teeth;i++) {
        float a0=(float)i/teeth*2.0f*3.14159f;
        float a1=((float)i+0.5f)/teeth*2.0f*3.14159f;
        float a2=((float)i+1.0f)/teeth*2.0f*3.14159f;
        glBegin(GL_TRIANGLES);
        glVertex2f(cos(a0)*radius,      sin(a0)*radius);
        glVertex2f(cos(a2)*radius,      sin(a2)*radius);
        glVertex2f(cos(a1)*(radius+12), sin(a1)*(radius+12));
        glEnd();
    }
    glColor3f(fase==2 ? 0.42f : 0.52f, fase==2 ? 0.43f : 0.52f, fase==2 ? 0.46f : 0.52f);
    glBegin(GL_TRIANGLE_FAN); glVertex2f(0,0);
    for (i=0;i<=360;i++) { float a=i*3.14159f/180.0f; glVertex2f(cos(a)*radius,sin(a)*radius); }
    glEnd();
    glColor3f(fase==2 ? 0.20f : 0.08f, fase==2 ? 0.13f : 0.08f, fase==2 ? 0.08f : 0.08f);
    glBegin(GL_TRIANGLE_FAN); glVertex2f(0,0);
    for (i=0;i<=360;i++) { float a=i*3.14159f/180.0f; glVertex2f(cos(a)*(radius*0.28f),sin(a)*(radius*0.28f)); }
    glEnd();
    glPopMatrix();
}


void desenharBotao(Retangulo r) {
    if (fase == 2) {
        float inner = botaoPressionado ? 0.24f : 0.68f;
        glColor3f(0.31f,0.22f,0.15f);
        glBegin(GL_QUADS);
        glVertex2f(r.x-6,r.y-4); glVertex2f(r.x+r.w+6,r.y-4);
        glVertex2f(r.x+r.w+6,r.y+r.h+4); glVertex2f(r.x-6,r.y+r.h+4);
        glEnd();

        glColor3f(inner, inner*0.56f, 0.18f);
        glBegin(GL_QUADS);
        glVertex2f(r.x,r.y); glVertex2f(r.x+r.w,r.y);
        glVertex2f(r.x+r.w,r.y+r.h); glVertex2f(r.x,r.y+r.h);
        glEnd();

        glColor3f(0.45f,0.28f,0.14f);
        glLineWidth(2.0f);
        glBegin(GL_LINE_LOOP);
        glVertex2f(r.x,r.y); glVertex2f(r.x+r.w,r.y);
        glVertex2f(r.x+r.w,r.y+r.h); glVertex2f(r.x,r.y+r.h);
        glEnd();
        glLineWidth(1.0f);
        return;
    }

    {
        float col = botaoPressionado ? 0.0f : 1.0f;
        glColor3f(col,col*0.8f,0.0f);
        glBegin(GL_QUADS);
        glVertex2f(r.x,r.y); glVertex2f(r.x+r.w,r.y);
        glVertex2f(r.x+r.w,r.y+r.h); glVertex2f(r.x,r.y+r.h);
        glEnd();
        glColor3f(0.8f,0.6f,0.0f); glLineWidth(2.0f);
        glBegin(GL_LINE_LOOP);
        glVertex2f(r.x,r.y); glVertex2f(r.x+r.w,r.y);
        glVertex2f(r.x+r.w,r.y+r.h); glVertex2f(r.x,r.y+r.h);
        glEnd();
        glLineWidth(1.0f);
    }
}


void desenharCaixa(Caixa b) {
    if (fase == 2) {
        Retangulo r = criarRetangulo(b.x, b.y, b.w, b.h);
        desenharPlataformaPedra(r, 0.49f, 0.33f, 0.20f);
        glColor3f(0.29f,0.17f,0.08f);
        glLineWidth(2.0f);
        glBegin(GL_LINES);
        glVertex2f(r.x+8.0f,r.y+10.0f); glVertex2f(r.x+r.w-9.0f,r.y+r.h-12.0f);
        glVertex2f(r.x+10.0f,r.y+r.h-10.0f); glVertex2f(r.x+r.w-12.0f,r.y+12.0f);
        glEnd();
        glLineWidth(1.0f);
        return;
    }

    glColor3f(0.15f,0.15f,0.15f);
    glBegin(GL_QUADS);
    glVertex2f(b.x,b.y); glVertex2f(b.x+b.w,b.y);
    glVertex2f(b.x+b.w,b.y+b.h); glVertex2f(b.x,b.y+b.h);
    glEnd();
    glColor3f(0.9f,0.9f,0.9f); glLineWidth(2.0f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(b.x,b.y); glVertex2f(b.x+b.w,b.y);
    glVertex2f(b.x+b.w,b.y+b.h); glVertex2f(b.x,b.y+b.h);
    glEnd();
    glLineWidth(1.0f);
}


void desenharBolaPendulo() {
    int i;
    float bx = pivoBolaX + sin(anguloBola)*comprimentoCordaBola;
    float by = pivoBolaY - cos(anguloBola)*comprimentoCordaBola;

    if (fase == 2) {
        
        for (i = 0; i < 8; i++) {
            float t0 = (float)i / 8.0f;
            float t1 = (float)(i + 1) / 8.0f;
            float x0 = pivoBolaX + (bx - pivoBolaX) * t0;
            float y0 = pivoBolaY + (by - pivoBolaY) * t0;
            float x1 = pivoBolaX + (bx - pivoBolaX) * t1;
            float y1 = pivoBolaY + (by - pivoBolaY) * t1;
            glColor3f(0.41f,0.28f,0.18f);
            glLineWidth(3.0f);
            glBegin(GL_LINES);
            glVertex2f(x0,y0); glVertex2f(x1,y1);
            glEnd();
            glLineWidth(1.0f);
        }

        glColor3f(0.39f,0.40f,0.43f);
        glBegin(GL_TRIANGLE_FAN); glVertex2f(bx,by);
        for (i=0;i<=360;i++) { float a=i*3.14159f/180.0f; glVertex2f(bx+cos(a)*raioBola,by+sin(a)*raioBola); }
        glEnd();

        glColor3f(0.23f,0.21f,0.19f);
        glLineWidth(2.0f);
        glBegin(GL_LINE_LOOP);
        for (i=0;i<=360;i++) { float a=i*3.14159f/180.0f; glVertex2f(bx+cos(a)*raioBola,by+sin(a)*raioBola); }
        glEnd();
        glLineWidth(1.0f);
        return;
    }

    glColor3f(0.6f,0.4f,0.2f); glLineWidth(2.0f);
    glBegin(GL_LINES);
    glVertex2f(pivoBolaX,pivoBolaY); glVertex2f(bx,by);
    glEnd();
    glLineWidth(1.0f);

    glColor3f(0.45f,0.45f,0.5f);
    glBegin(GL_TRIANGLE_FAN); glVertex2f(bx,by);
    for (i=0;i<=360;i++) { float a=i*3.14159f/180.0f; glVertex2f(bx+cos(a)*raioBola,by+sin(a)*raioBola); }
    glEnd();
    glColor3f(0.3f,0.3f,0.35f); glLineWidth(2.0f);
    glBegin(GL_LINE_LOOP);
    for (i=0;i<=360;i++) { float a=i*3.14159f/180.0f; glVertex2f(bx+cos(a)*raioBola,by+sin(a)*raioBola); }
    glEnd();
    glLineWidth(1.0f);
}


void desenharLua(Retangulo r) {
    int i;
    float cx=r.x+r.w/2.0f, cy=r.y+r.h/2.0f, rad=r.w/2.0f;
    float t = (float)glutGet(GLUT_ELAPSED_TIME);
    float pulse = 0.78f + 0.22f*sinf(t*0.0045f);

    
    glColor4f(0.95f,0.95f,0.85f,0.16f*pulse);
    glBegin(GL_TRIANGLE_FAN); glVertex2f(cx,cy);
    for (i=0;i<=360;i++) {
        float a=i*3.1415f/180.0f;
        glVertex2f(cx+cos(a)*rad*1.35f, cy+sin(a)*rad*1.35f);
    }
    glEnd();

    
    glColor3f(0.95f*pulse,0.95f*pulse,0.83f*pulse);
    glBegin(GL_TRIANGLE_FAN); glVertex2f(cx,cy);
    for (i=0;i<=360;i++) glVertex2f(cx+cos(i*3.1415f/180.0f)*rad, cy+sin(i*3.1415f/180.0f)*rad);
    glEnd();

    
    glColor3f(0.05f,0.05f,0.10f);
    glBegin(GL_TRIANGLE_FAN); glVertex2f(cx+rad*0.45f,cy+rad*0.02f);
    for (i=0;i<=360;i++) {
        float a=i*3.1415f/180.0f;
        glVertex2f(cx+rad*0.45f+cos(a)*rad*0.93f, cy+rad*0.02f+sin(a)*rad*0.98f);
    }
    glEnd();
}


void desenharSprite(Jogador p, GLuint tex) {
    float left,right;
    if (!tex) return;
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glBindTexture(GL_TEXTURE_2D,tex);
    glColor4f(1,1,1,1);
    left=p.facingRight?0.0f:1.0f; right=p.facingRight?1.0f:0.0f;
    glBegin(GL_QUADS);
    glTexCoord2f(left, 0); glVertex2f(p.x,      p.y);
    glTexCoord2f(right,0); glVertex2f(p.x+p.w,  p.y);
    glTexCoord2f(right,1); glVertex2f(p.x+p.w,  p.y+p.h);
    glTexCoord2f(left, 1); glVertex2f(p.x,       p.y+p.h);
    glEnd();
    glDisable(GL_TEXTURE_2D);
}


void desenharItemSuperPuloAnimado(Retangulo r) {
    float floatOffset = sinf(faseFlutuacaoSuperPulo) * 6.0f;

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glColor4f(0.05f, 0.05f, 0.05f, 0.22f);
    glBegin(GL_QUADS);
    glVertex2f(r.x + 4.0f, r.y - 6.0f);
    glVertex2f(r.x + r.w - 4.0f, r.y - 6.0f);
    glVertex2f(r.x + r.w - 1.0f, r.y - 1.0f);
    glVertex2f(r.x + 1.0f, r.y - 1.0f);
    glEnd();

    if (texItemSuperPulo) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texItemSuperPulo);
        glColor4f(1.0f, 1.0f, 1.0f, 1.0f);

        glPushMatrix();
        glTranslatef(0.0f, floatOffset, 0.0f);
        glBegin(GL_QUADS);
        glTexCoord2f(0.0f, 0.0f); glVertex2f(r.x,       r.y);
        glTexCoord2f(1.0f, 0.0f); glVertex2f(r.x + r.w, r.y);
        glTexCoord2f(1.0f, 1.0f); glVertex2f(r.x + r.w, r.y + r.h);
        glTexCoord2f(0.0f, 1.0f); glVertex2f(r.x,       r.y + r.h);
        glEnd();
        glPopMatrix();

        glDisable(GL_TEXTURE_2D);
        return;
    }

    glPushMatrix();
    glTranslatef(0.0f, floatOffset, 0.0f);
    desenharRetangulo(r,0.4f,1.0f,0.4f);
    glPopMatrix();
}


static int medirTextoBitmapPtBr(void* font, const char* text) {
    int largura = 0;
    int i;
    void* fonteBitmap = font ? font : GLUT_BITMAP_HELVETICA_18;

    for (i = 0; text[i]; i++) {
        largura += glutBitmapWidth(fonteBitmap, (unsigned char)(text[i] & 0x7F));
    }
    return largura;
}


float medirTextoStrokePtBr(void* font, const char* text) {
    float largura = 0.0f;
    int i;
    void* fonteStroke = font ? font : GLUT_STROKE_ROMAN;

    for (i = 0; text[i]; i++) {
        largura += (float)glutStrokeWidth(fonteStroke, (unsigned char)(text[i] & 0x7F));
    }

    return largura;
}


void desenharTexto(float x, float y, const char* text) {
    int i;

    glRasterPos2f(x, y);
    for (i = 0; text[i]; i++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, (unsigned char)(text[i] & 0x7F));
}


void desenharTextoCentralizado(float x, float y, const char* text) {
    int winW = glutGet(GLUT_WINDOW_WIDTH);
    int textW = medirTextoBitmapPtBr(GLUT_BITMAP_HELVETICA_18, text);
    float textWVirtual = (float)textW;

    if (winW > 0) {
        textWVirtual *= (float)WIDTH / (float)winW;
    }

    desenharTexto(x - textWVirtual * 0.5f, y, text);
}


void desenharTextoGrande(float x, float y, const char* text, float scale) {
    int i;

    glPushMatrix();
    glTranslatef(x, y, 0.0f);
    glScalef(scale, scale, 1.0f);
    for (i = 0; text[i]; i++) glutStrokeCharacter(GLUT_STROKE_ROMAN, (unsigned char)(text[i] & 0x7F));
    glPopMatrix();
}


void desenharTextoGrandeCentralizado(float x, float y, const char* text, float scale) {
    float textW = medirTextoStrokePtBr(GLUT_STROKE_ROMAN, text) * scale;
    float baselineOffset = ((STROKE_ASCENT - STROKE_DESCENT) * 0.5f) * scale;
    desenharTextoGrande(x - textW * 0.5f, y - baselineOffset, text, scale);
}


static float medirTextoGrandeEspacadoAscii(const char* text, float scale, float tracking) {
    float largura = 0.0f;
    int i;

    for (i = 0; text[i]; i++) {
        char glyph[2] = { text[i], '\0' };
        largura += medirTextoStrokePtBr(GLUT_STROKE_ROMAN, glyph) * scale;
        if (text[i + 1]) largura += tracking;
    }

    return largura;
}


static void desenharTextoGrandeEspacadoAscii(float x, float y, const char* text, float scale, float tracking) {
    float cursor = x;
    int i;

    for (i = 0; text[i]; i++) {
        char glyph[2] = { text[i], '\0' };
        desenharTextoGrande(cursor, y, glyph, scale);
        cursor += medirTextoStrokePtBr(GLUT_STROKE_ROMAN, glyph) * scale;
        if (text[i + 1]) cursor += tracking;
    }
}


void desenharTituloMenuPrincipal(float x, float y) {
    const char* titulo = "PAIRFALL";
    const float scale = 0.34f;
    const float tracking = 4.0f;
    const float largura = medirTextoGrandeEspacadoAscii(titulo, scale, tracking);
    int i;

    glPushAttrib(GL_CURRENT_BIT | GL_ENABLE_BIT | GL_LINE_BIT | GL_POLYGON_BIT);
    glDisable(GL_TEXTURE_2D);

    glLineWidth(1.0f);
    glColor4f(0.17f,0.22f,0.27f,0.24f);
    glBegin(GL_LINES);
    glVertex2f(x + 8.0f, y - 6.0f);
    glVertex2f(x + largura + 10.0f, y - 6.0f);
    glEnd();

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glColor4f(0.95f,0.97f,0.99f,0.06f);
    desenharTextoGrandeEspacadoAscii(x + 0.8f, y + 0.6f, titulo, scale, tracking);

    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    for (i = 5; i >= 1; i--) {
        float alpha = 0.10f + 0.03f * (float)(6 - i);
        glColor4f(0.15f,0.20f,0.24f,alpha);
        glLineWidth(1.0f);
        desenharTextoGrandeEspacadoAscii(x + 4.0f * i, y - 0.9f * i, titulo, scale, tracking);
    }

    glColor4f(0.07f,0.10f,0.12f,0.68f);
    glLineWidth(1.15f);
    desenharTextoGrandeEspacadoAscii(x - 1.6f, y - 1.4f, titulo, scale, tracking);

    glColor4f(0.98f,0.99f,1.0f,0.98f);
    glLineWidth(1.25f);
    desenharTextoGrandeEspacadoAscii(x, y, titulo, scale, tracking);

    glColor4f(0.82f,0.88f,0.92f,0.36f);
    glLineWidth(1.0f);
    desenharTextoGrandeEspacadoAscii(x + 2.2f, y + 1.8f, titulo, scale, tracking);

    glPopAttrib();
}


void desenharEstrela(float cx, float cy, float outerR, float innerR) {
    int i;
    float vx[10], vy[10];

    for (i = 0; i < 10; i++) {
        float a = -3.14159f / 2.0f + i * 3.14159f / 5.0f;
        float r = (i % 2 == 0) ? outerR : innerR;
        vx[i] = cx + cos(a) * r;
        vy[i] = cy + sin(a) * r;
    }

    glBegin(GL_TRIANGLES);
    for (i = 0; i < 10; i++) {
        int j = (i + 1) % 10;
        glVertex2f(cx, cy);
        glVertex2f(vx[i], vy[i]);
        glVertex2f(vx[j], vy[j]);
    }
    glEnd();

    glColor3f(0.15f, 0.15f, 0.15f);
    glLineWidth(1.0f);
    glBegin(GL_LINE_LOOP);
    for (i = 0; i < 10; i++) glVertex2f(vx[i], vy[i]);
    glEnd();
}


void desenharEstrelasHud(float x, float y, int total, int filled) {
    int i;
    float spacing = 20.0f;
    for (i = 0; i < total; i++) {
        if (i < filled) glColor3f(1.0f, 0.85f, 0.2f);
        else glColor3f(0.35f, 0.35f, 0.35f);
        desenharEstrela(x + i * spacing, y, 7.5f, 3.4f);
    }
}


void desenharEstrelasCeuFase1(void) {
    int i;
    static const float stars[][3] = {
        {95.0f, 600.0f, 2.2f}, {170.0f, 560.0f, 1.7f}, {250.0f, 615.0f, 2.0f},
        {335.0f, 575.0f, 1.8f}, {420.0f, 605.0f, 2.1f}, {505.0f, 565.0f, 1.6f},
        {595.0f, 620.0f, 1.9f}, {680.0f, 580.0f, 2.0f}, {760.0f, 610.0f, 1.7f},
        {940.0f, 600.0f, 1.9f}, {1020.0f, 615.0f, 2.1f}, {1070.0f, 575.0f, 1.8f}
    };
    float t = (float)glutGet(GLUT_ELAPSED_TIME);

    for (i = 0; i < (int)(sizeof(stars)/sizeof(stars[0])); i++) {
        float pulse = 0.55f + 0.45f*sinf(t*0.006f + (float)i*0.9f);
        float b = 0.55f + 0.40f*pulse;
        float x = stars[i][0];
        float y = stars[i][1];
        float s = stars[i][2];

        glColor4f(b,b,b*0.96f,0.85f);
        glBegin(GL_QUADS);
        glVertex2f(x-s,y-s); glVertex2f(x+s,y-s);
        glVertex2f(x+s,y+s); glVertex2f(x-s,y+s);
        glEnd();

        glColor4f(b,b,b,0.75f);
        glBegin(GL_LINES);
        glVertex2f(x-s*2.2f,y); glVertex2f(x+s*2.2f,y);
        glVertex2f(x,y-s*2.2f); glVertex2f(x,y+s*2.2f);
        glEnd();
    }
}


void desenharPiramideDeserto(float baseX, float baseY, float baseW, float peakH, float shade) {
    float peakX = baseX + baseW * 0.50f;
    float peakY = baseY + peakH;

    glColor4f(0.58f + shade*0.08f,0.44f + shade*0.05f,0.28f + shade*0.03f,0.70f);
    glBegin(GL_TRIANGLES);
    glVertex2f(baseX, baseY);
    glVertex2f(peakX, peakY);
    glVertex2f(baseX + baseW, baseY);
    glEnd();

    glColor4f(0.72f + shade*0.06f,0.60f + shade*0.04f,0.42f + shade*0.03f,0.34f);
    glBegin(GL_TRIANGLES);
    glVertex2f(baseX + baseW * 0.16f, baseY);
    glVertex2f(peakX, peakY);
    glVertex2f(baseX + baseW * 0.50f, baseY);
    glEnd();

    glColor4f(0.40f,0.27f,0.17f,0.24f);
    glBegin(GL_LINES);
    glVertex2f(baseX + baseW * 0.22f, baseY + peakH * 0.18f);
    glVertex2f(baseX + baseW * 0.49f, baseY + peakH * 0.72f);
    glVertex2f(baseX + baseW * 0.40f, baseY + peakH * 0.10f);
    glVertex2f(baseX + baseW * 0.67f, baseY + peakH * 0.58f);
    glEnd();
}

void desenharCeuTemploFase2(void) {
    glBegin(GL_QUADS);
    glColor3f(0.56f,0.80f,0.90f); glVertex2f(0,HEIGHT);
    glColor3f(0.56f,0.80f,0.90f); glVertex2f(WIDTH,HEIGHT);
    glColor3f(0.94f,0.74f,0.49f); glVertex2f(WIDTH,HEIGHT*0.48f);
    glColor3f(0.94f,0.74f,0.49f); glVertex2f(0,HEIGHT*0.48f);
    glEnd();

    desenharSol(78.0f, 555.0f, 38.0f);
    desenharNuvem(205.0f, 535.0f, 1.0f);
    desenharNuvem(505.0f, 575.0f, 0.82f);
    desenharNuvem(815.0f, 555.0f, 0.95f);

    glBegin(GL_QUADS);
    glColor3f(0.82f,0.56f,0.33f); glVertex2f(0,HEIGHT*0.48f);
    glColor3f(0.82f,0.56f,0.33f); glVertex2f(WIDTH,HEIGHT*0.48f);
    glColor3f(0.64f,0.41f,0.24f); glVertex2f(WIDTH,0);
    glColor3f(0.64f,0.41f,0.24f); glVertex2f(0,0);
    glEnd();

    desenharPiramideDeserto(0.0f,   340.0f, 350.0f, 200.0f, 0.00f);
    desenharPiramideDeserto(170.0f, 340.0f, 540.0f, 195.0f, 0.08f);
    desenharPiramideDeserto(570.0f, 340.0f, 500.0f, 195.0f, -0.05f);
    desenharPiramideDeserto(860.0f, 340.0f, 240.0f, 145.0f, -0.12f);

}


void desenharSol(float cx, float cy, float radius) {
    int i;
    float glowRadius = radius * 1.62f;

    glColor4f(0.96f,0.88f,0.60f,0.30f);
    glBegin(GL_TRIANGLE_FAN); glVertex2f(cx,cy);
    for (i = 0; i <= 360; i++) {
        float a = i * 3.14159f / 180.0f;
        glVertex2f(cx + cosf(a) * glowRadius, cy + sinf(a) * glowRadius);
    }
    glEnd();

    glColor3f(1.0f,0.92f,0.00f);
    glBegin(GL_TRIANGLE_FAN); glVertex2f(cx,cy);
    for (i = 0; i <= 360; i++) {
        float a = i * 3.14159f / 180.0f;
        glVertex2f(cx + cosf(a) * radius, cy + sinf(a) * radius);
    }
    glEnd();
}


void desenharNuvem(float x, float y, float scale) {
    int i;
    static const float puffs[][3] = {
        {10.0f, 10.0f, 16.0f},
        {24.0f, 26.0f, 18.0f},
        {44.0f, 18.0f, 24.0f},
        {68.0f, 20.0f, 24.0f},
        {92.0f, 18.0f, 22.0f},
        {114.0f, 14.0f, 16.0f},
        {26.0f, -1.0f, 14.0f},
        {54.0f, -4.0f, 15.0f},
        {82.0f, -3.0f, 14.0f},
        {106.0f, -1.0f, 12.0f}
    };

    glColor3f(1.0f,1.0f,1.0f);
    for (i = 0; i < (int)(sizeof(puffs) / sizeof(puffs[0])); i++) {
        float cx = x + puffs[i][0] * scale;
        float cy = y + puffs[i][1] * scale;
        float rad = puffs[i][2] * scale;
        int step;

        glBegin(GL_TRIANGLE_FAN); glVertex2f(cx,cy);
        for (step = 0; step <= 360; step++) {
            float a = step * 3.14159f / 180.0f;
            glVertex2f(cx + cosf(a) * rad, cy + sinf(a) * rad);
        }
        glEnd();
    }
}


void desenharPlataformaPedra(Retangulo r, float baseR, float baseG, float baseB) {
    float inset = r.h > 14.0f ? 4.0f : 2.0f;
    glColor3f(baseR,baseG,baseB);
    glBegin(GL_QUADS);
    glVertex2f(r.x,r.y); glVertex2f(r.x+r.w,r.y);
    glVertex2f(r.x+r.w,r.y+r.h); glVertex2f(r.x,r.y+r.h);
    glEnd();

    glColor3f(baseR+0.09f,baseG+0.08f,baseB+0.05f);
    glBegin(GL_QUADS);
    glVertex2f(r.x,r.y+r.h-inset); glVertex2f(r.x+r.w,r.y+r.h-inset);
    glVertex2f(r.x+r.w,r.y+r.h); glVertex2f(r.x,r.y+r.h);
    glEnd();

    glColor3f(baseR-0.09f,baseG-0.07f,baseB-0.04f);
    glBegin(GL_QUADS);
    glVertex2f(r.x,r.y); glVertex2f(r.x+r.w,r.y);
    glVertex2f(r.x+r.w,r.y+inset); glVertex2f(r.x,r.y+inset);
    glEnd();

    glColor3f(baseR-0.15f,baseG-0.12f,baseB-0.08f);
    glLineWidth(1.5f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(r.x,r.y); glVertex2f(r.x+r.w,r.y);
    glVertex2f(r.x+r.w,r.y+r.h); glVertex2f(r.x,r.y+r.h);
    glEnd();

    glLineWidth(1.0f);
}


void desenharReliquiaTemplo(Retangulo r) {
    int i;
    float cx=r.x+r.w/2.0f, cy=r.y+r.h/2.0f, rad=r.w/2.0f;
    float t = (float)glutGet(GLUT_ELAPSED_TIME);
    float pulse = 0.82f + 0.18f*sinf(t*0.004f);

    glColor4f(0.99f,0.82f,0.36f,0.18f*pulse);
    glBegin(GL_TRIANGLE_FAN); glVertex2f(cx,cy);
    for (i=0;i<=360;i++) {
        float a=i*3.14159f/180.0f;
        glVertex2f(cx+cos(a)*rad*1.45f, cy+sin(a)*rad*1.45f);
    }
    glEnd();

    glColor3f(0.78f*pulse,0.40f*pulse,0.14f*pulse);
    glBegin(GL_QUADS);
    glVertex2f(cx-rad*0.42f, cy-rad*0.90f);
    glVertex2f(cx+rad*0.42f, cy-rad*0.90f);
    glVertex2f(cx+rad*0.42f, cy+rad*0.90f);
    glVertex2f(cx-rad*0.42f, cy+rad*0.90f);
    glEnd();

    glColor3f(0.96f*pulse,0.86f*pulse,0.53f*pulse);
    glBegin(GL_TRIANGLE_FAN); glVertex2f(cx,cy-rad*0.18f);
    for (i=0;i<=360;i++) {
        float a=i*3.14159f/180.0f;
        glVertex2f(cx+cos(a)*rad*0.62f, cy-rad*0.18f+sin(a)*rad*0.62f);
    }
    glEnd();

    glColor3f(0.35f,0.20f,0.08f);
    glLineWidth(2.0f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(cx-rad*0.42f, cy-rad*0.90f);
    glVertex2f(cx+rad*0.42f, cy-rad*0.90f);
    glVertex2f(cx+rad*0.42f, cy+rad*0.90f);
    glVertex2f(cx-rad*0.42f, cy+rad*0.90f);
    glEnd();

    glBegin(GL_LINES);
    glVertex2f(cx-rad*0.42f,cy-rad*0.18f); glVertex2f(cx+rad*0.42f,cy-rad*0.18f);
    glVertex2f(cx-rad*0.42f,cy+rad*0.22f); glVertex2f(cx+rad*0.42f,cy+rad*0.22f);
    glEnd();
    glLineWidth(1.0f);
}


void salvarCaptura(void) {
    int w = glutGet(GLUT_WINDOW_WIDTH);
    int h = glutGet(GLUT_WINDOW_HEIGHT);
    unsigned char* pixels; 
    unsigned char* bgrRow; 
    int y, x;
    char path[128];
    FILE* f;
    int rowSize, dataSize, fileSize, offset;
    unsigned char fileHeader[14]; 
    unsigned char infoHeader[40]; 

    if (w <= 0 || h <= 0) return;

    pixels = (unsigned char*)malloc((size_t)w * (size_t)h * 3u);
    if (!pixels) return;

    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    
    glReadBuffer(GL_FRONT);
    glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, pixels);

    _mkdir("screenshots");
    sprintf(path, "screenshots/screenshot_%03d.bmp", contadorCapturas++);
    f = fopen(path, "wb");
    if (!f) { free(pixels); return; }

    rowSize  = ((w * 3 + 3) / 4) * 4;
    dataSize = rowSize * h;
    offset   = 14 + 40;
    fileSize = offset + dataSize;

    
    memset(fileHeader, 0, sizeof(fileHeader));
    memset(infoHeader, 0, sizeof(infoHeader));

    fileHeader[0] = 'B'; fileHeader[1] = 'M';
    fileHeader[2] = (unsigned char)(fileSize);
    fileHeader[3] = (unsigned char)(fileSize >> 8);
    fileHeader[4] = (unsigned char)(fileSize >> 16);
    fileHeader[5] = (unsigned char)(fileSize >> 24);
    fileHeader[10] = (unsigned char)(offset);

    infoHeader[0] = 40;
    infoHeader[4] = (unsigned char)(w);
    infoHeader[5] = (unsigned char)(w >> 8);
    infoHeader[6] = (unsigned char)(w >> 16);
    infoHeader[7] = (unsigned char)(w >> 24);
    infoHeader[8] = (unsigned char)(h);
    infoHeader[9] = (unsigned char)(h >> 8);
    infoHeader[10] = (unsigned char)(h >> 16);
    infoHeader[11] = (unsigned char)(h >> 24);
    infoHeader[12] = 1;
    infoHeader[14] = 24;

    fwrite(fileHeader, 1, sizeof(fileHeader), f);
    fwrite(infoHeader, 1, sizeof(infoHeader), f);

    bgrRow = (unsigned char*)calloc((size_t)rowSize, 1);
    if (!bgrRow) { fclose(f); free(pixels); return; }

    
    for (y = 0; y < h; y++) {
        unsigned char* src = pixels + (size_t)y * (size_t)w * 3u;
        for (x = 0; x < w; x++) {
            bgrRow[x * 3 + 0] = src[x * 3 + 2];
            bgrRow[x * 3 + 1] = src[x * 3 + 1];
            bgrRow[x * 3 + 2] = src[x * 3 + 0];
        }
        fwrite(bgrRow, 1, (size_t)rowSize, f);
    }

    free(bgrRow);
    fclose(f);
    free(pixels);

    {
        char msg[180];
        sprintf(msg, "Print salvo: %s", path);
        registrarHistorico(msg);
    }
}


void registrarHistorico(const char* event) {
    FILE* f = fopen("historico_jogo.txt", "a");
    time_t now;
    struct tm* ti;
    char stamp[64];
    if (!f) return;

    now = time(NULL);
    ti = localtime(&now);
    
    if (ti) strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S", ti);
    else strcpy(stamp, "sem-data");

    fprintf(
        f,
        "%s | %s | fase=%d estrelas=%d mortes=%d\n",
        stamp, event, fase, estrelasNestaFase, mortesNestaFase
    );
    fclose(f);
}






bool colide(Retangulo a, Retangulo b) {
    return a.x<b.x+b.w && a.x+a.w>b.x && a.y<b.y+b.h && a.y+a.h>b.y;
}


void resolverColisao(Jogador* p, Jogador* other, Retangulo r, bool isPlayer) {
    Retangulo pRect = obterHitboxJogador(p);
    if (!colide(pRect,r)) return;
    float pcx=pRect.x+pRect.w/2.0f, pcy=pRect.y+pRect.h/2.0f;
    float rcx=r.x+r.w/2.0f,   rcy=r.y+r.h/2.0f;
    float ovX=(pRect.w+r.w)/2.0f-fabs(pcx-rcx);
    float ovY=(pRect.h+r.h)/2.0f-fabs(pcy-rcy);
    if (ovX < ovY) {
        if (pcx>rcx) { p->x+=ovX; if (isPlayer) other->x-=ovX*0.5f; }
        else         { p->x-=ovX; if (isPlayer) other->x+=ovX*0.5f; }
        p->vx=0;
    } else {
        if (pcy>rcy) { p->y+=ovY; p->vy=0; p->onGround=true; }
        else         { p->y-=ovY; p->vy=0; }
    }
}


void resolverColisaoJogadorCaixa(Jogador* p, Caixa* b) {
    Retangulo bRect=criarRetangulo(b->x,b->y,b->w,b->h);
    Retangulo pRect=obterHitboxJogador(p);
    if (!colide(pRect,bRect)) return;

    float pcx=pRect.x+pRect.w/2.0f, bcx=b->x+b->w/2.0f;
    float pcy=pRect.y+pRect.h/2.0f, bcy=b->y+b->h/2.0f;
    float ovX=(pRect.w+b->w)/2.0f-fabs(pcx-bcx);
    float ovY=(pRect.h+b->h)/2.0f-fabs(pcy-bcy);

    if (ovX < ovY) {
        if (pcx < bcx) {
            b->x += ovX;
            if (p->vx > 0) b->vx = p->vx;
        } else {
            b->x -= ovX;
            if (p->vx < 0) b->vx = p->vx;
        }
    } else {
        if (pcy > bcy) { p->y+=ovY; p->vy=0; p->onGround=true; }
        else           { b->y-=ovY; b->vy=0; b->onGround=true; }
    }
}


void resolverCaixaNoChao(Caixa* b, Retangulo r) {
    if (!colide(criarRetangulo(b->x,b->y,b->w,b->h),r)) return;
    float bcy=b->y+b->h/2.0f, rcy=r.y+r.h/2.0f;
    float ovY=(b->h+r.h)/2.0f-fabs(bcy-rcy);
    float ovX=(b->w+r.w)/2.0f-fabs((b->x+b->w/2.0f)-(r.x+r.w/2.0f));
    if (ovY < ovX) {
        if (bcy>rcy) { b->y+=ovY; b->vy=0; b->onGround=true; }
        else         { b->y-=ovY; b->vy=0; }
    } else {
        if (b->x+b->w/2.0f > r.x+r.w/2.0f) b->x+=ovX;
        else b->x-=ovX;
        b->vx=0;
    }
}


void atualizarCaixa(Caixa* b) {
    
    b->vy += GRAVITY;
    if (b->vy < -15.0f) b->vy=-15.0f;
    b->x += b->vx; b->y += b->vy;
    b->onGround = false;
    b->vx *= 0.8f;

    resolverCaixaNoChao(b, chao_inicio);
    resolverCaixaNoChao(b, chao_fim);
    if (fase==2 && fossoVisivel) resolverCaixaNoChao(b, chaoFosso);

    if (b->x < 0)          { b->x=0;           b->vx=0; }
    if (b->x+b->w > WIDTH)  { b->x=WIDTH-b->w;  b->vx=0; }
    
    if (b->y < -200)        { b->y=chao_inicio.y+chao_inicio.h; b->vy=0; }
}


bool colideBola(float px, float py, float pw, float ph) {
    float bx=pivoBolaX+sin(anguloBola)*comprimentoCordaBola;
    float by=pivoBolaY-cos(anguloBola)*comprimentoCordaBola;
    float cx=fmax(px,fmin(bx,px+pw));
    float cy=fmax(py,fmin(by,py+ph));
    float dx=bx-cx, dy=by-cy;
    return (dx*dx+dy*dy)<(raioBola*raioBola);
}


bool colideSerra(float px, float py, float pw, float ph) {
    
    if (posYSerra >= SAW_DOWN_Y + 150.0f) return false;

    float sawCX   = retanguloSerra.x + retanguloSerra.w / 2.0f;
    float sawR    = retanguloSerra.w / 2.0f;   
    float sawTop  = retanguloSerra.y;
    float sawBot  = retanguloSerra.y + retanguloSerra.h;

    
    bool hOverlap = (px + pw > sawCX - sawR) && (px < sawCX + sawR);
    bool vOverlap = (py + ph > sawTop)        && (py < sawBot);

    return hOverlap && vOverlap;
}


void aoMorrerJogador(void) {
    mortesNestaFase++;
    estrelasNestaFase = 3 - mortesNestaFase;
    if (estrelasNestaFase < 0) estrelasNestaFase = 0;
    registrarHistorico("Morte de jogador");
    if (estrelasNestaFase <= 0) {
        salvarResultadosFaseAtual();
        soundStopAll();
        estadoAtual = FIM_DE_JOGO;
        soundPlay(SOUND_GAME_OVER);
        registrarHistorico("Game over: sem estrelas");
        return;
    }
    carregarFase(fase);
    soundPlay(SOUND_DEATH);
}


void aplicarFisica(Jogador* p, Jogador* other) {
    bool* finished = (p == &p1) ? &p1Concluiu : &p2Concluiu;
    if (*finished) return;

    p->vy += GRAVITY;
    if (p->vy < -15.0f) p->vy=-15.0f;
    p->x += p->vx; p->y += p->vy;
    p->onGround = false;

    resolverColisao(p,NULL,chao_inicio,false);
    resolverColisao(p,NULL,chao_fim,false);
    if (fase==1) resolverColisao(p,NULL,plataforma_central,false);

    if (fase==2) {
        resolverColisao(p,NULL,plataformaSuperior2,false);
        if (fossoVisivel) resolverColisao(p,NULL,chaoFosso,false);
    }

    Retangulo oRect=obterHitboxJogador(other);
    resolverColisao(p,other,oRect,true);

    if (fase==2) resolverColisaoJogadorCaixa(p,&caixaEmpurravel);

    
    if (p->x >= WIDTH) {
        *finished = true;
        p->x = WIDTH + 20.0f;
        p->vx = 0.0f;
        p->vy = 0.0f;
        p->onGround = true;
        return;
    }
    if (p->x < 0) p->x=0;

    Retangulo pr=obterHitboxJogador(p);

    
    if (!jumpItemCollected && colide(pr,item_super_pulo)) {
        jumpItemCollected=true;
        p1.hasJumpBoost = true;
        p2.hasJumpBoost = true;
        
        
        soundPlay(SOUND_PICKUP);
    }

    if (colide(pr,fosso_espinhos) || p->y < -50) { aoMorrerJogador(); return; }

    if (fase==2) {
        
        if (colideSerra(pr.x, pr.y, pr.w, pr.h)) { aoMorrerJogador(); return; }

        if (!fossoVisivel && pr.x+pr.w>chaoFosso.x && pr.x<chaoFosso.x+chaoFosso.w) {
            if (p->y < chao_inicio.y-60) { aoMorrerJogador(); return; }
        }
        if (p->y < -100) { aoMorrerJogador(); return; }
        if (colideBola(pr.x,pr.y,pr.w,pr.h)) { aoMorrerJogador(); return; }
    }

    if (colide(pr, lua_armadilha)) { aoMorrerJogador(); return; }
}






void atualizar(int v) {
    (void)v;
    sincronizarAudioPorEstado();
    if (estadoAtual == INICIANDO) {
        contadorFrames++;
        if (contadorFrames>=60) { contadorInicio--; contadorFrames=0; if (contadorInicio<=0) estadoAtual=JOGANDO; }
    } else if (estadoAtual == JOGANDO) {
        if (!p1Concluiu) {
            p1.vx=0;
            if (teclas['a']) { p1.vx=-SPEED; p1.facingRight=false; }
            if (teclas['d']) { p1.vx= SPEED; p1.facingRight=true;  }
            if (teclas['w'] && p1.onGround) p1.vy=p1.hasJumpBoost?JUMP_BOOST_FORCE:JUMP_BASE;
        } else {
            p1.vx = 0.0f; p1.vy = 0.0f;
        }

        if (!p2Concluiu) {
            p2.vx=0;
            if (teclas_especiais[GLUT_KEY_LEFT])  { p2.vx=-SPEED; p2.facingRight=false; }
            if (teclas_especiais[GLUT_KEY_RIGHT]) { p2.vx= SPEED; p2.facingRight=true;  }
            if (teclas_especiais[GLUT_KEY_UP] && p2.onGround) p2.vy=p2.hasJumpBoost?JUMP_BOOST_FORCE:JUMP_BASE;
        } else {
            p2.vx = 0.0f; p2.vy = 0.0f;
        }

        
        aplicarFisica(&p1,&p2);
        if (estadoAtual != JOGANDO) {
            glutPostRedisplay();
            glutTimerFunc(16,atualizar,0);
            return;
        }

        aplicarFisica(&p2,&p1);
        if (estadoAtual != JOGANDO) {
            glutPostRedisplay();
            glutTimerFunc(16,atualizar,0);
            return;
        }

        atualizarAnimacaoJogador(&p1Anim, &p1);
        atualizarAnimacaoJogador(&p2Anim, &p2);

        if (p1Concluiu && p2Concluiu) {
            proximaFase();
            glutPostRedisplay();
            glutTimerFunc(16,atualizar,0);
            return;
        }

        
        faseFlutuacaoSuperPulo += 0.09f;
        if (faseFlutuacaoSuperPulo > 2.0f * 3.14159f) faseFlutuacaoSuperPulo -= 2.0f * 3.14159f;

        if (fase == 2) {
            atualizarMapa2();
        }
    }

    glutPostRedisplay();
    glutTimerFunc(16,atualizar,0);
}


void exibir() {
    if (estadoAtual == VITORIA || estadoAtual == FIM_DE_JOGO)
        glClearColor(0.02f,0.03f,0.09f,1.0f);
    else if (fase==2&&(estadoAtual==JOGANDO||estadoAtual==INICIANDO))
        glClearColor(0.64f,0.45f,0.27f,1.0f);
    else
        glClearColor(0.05f,0.05f,0.1f,1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    if (estadoAtual == MENU) {
        desenharTelaMenu();
    } else if (estadoAtual == VITORIA) {
        desenharTelaVitoria();
    } else if (estadoAtual == FIM_DE_JOGO) {
        desenharTelaGameOver();
    } else {
        if (fase == 1) desenharEstrelasCeuFase1();
        if (fase == 2) desenharCeuTemploFase2();

        if (estadoAtual==INICIANDO) {
            
            char buf[8]; sprintf(buf,"%d",contadorInicio);
            float numScale = 0.30f;
            float startCenterX = WIDTH * 0.5f;
            float numberY = HEIGHT - 120.0f;
            float labelY = HEIGHT - 80.0f;

            glColor3f(0.10f,0.10f,0.10f);
            desenharTextoGrandeCentralizado(startCenterX + 2.0f, numberY - 2.0f, buf, numScale);
            glColor3f(1.0f,1.0f,1.0f);
            desenharTextoGrandeCentralizado(startCenterX, numberY, buf, numScale);

            glColor3f(fase==2?0.15f:0.88f,fase==2?0.15f:0.88f,fase==2?0.15f:0.88f);
            desenharTextoCentralizado(startCenterX, labelY, "Comecando em");
        }

        if (fase == 2) {
            desenharPlataformaPedra(chao_inicio, 0.55f, 0.38f, 0.23f);
            desenharPlataformaPedra(chao_fim,   0.55f, 0.38f, 0.23f);
        } else {
            desenharRetangulo(chao_inicio,0.45f,0.45f,0.45f);
            desenharRetangulo(criarRetangulo(chao_inicio.x,chao_inicio.y+chao_inicio.h-5,chao_inicio.w,5),0.45f,0.45f,0.45f);
            desenharRetangulo(chao_fim,0.45f,0.45f,0.45f);
            desenharRetangulo(criarRetangulo(chao_fim.x,chao_fim.y+chao_fim.h-5,chao_fim.w,5),0.45f,0.45f,0.45f);
        }

        if (fase == 1) desenharMapa1();
        else desenharMapa2();

        if (fase == 1) {
            desenharLua(lua_armadilha);
        }

        if (!jumpItemCollected) {
            desenharItemSuperPuloAnimado(item_super_pulo);
        }

        if (animCarregada()) {
            animDraw(&p1Anim, p1.x + p1.w * 0.5f, p1.y, (float)p1.w, (float)p1.h);
            animDraw(&p2Anim, p2.x + p2.w * 0.5f, p2.y, (float)p2.w, (float)p2.h);
        } else {
            desenharSprite(p1,texPlayer1);
            desenharSprite(p2,texPlayer2);
        }

        {
          int winW = glutGet(GLUT_WINDOW_WIDTH);
          int winH = glutGet(GLUT_WINDOW_HEIGHT);
          char hud[64];
          int hudW;
          float hudX = 10.0f;
          float hudY = (float)winH - 30.0f;
          float starsX;

          glMatrixMode(GL_PROJECTION);
          glPushMatrix();
          glLoadIdentity();
          gluOrtho2D(0, winW, 0, winH);

          glMatrixMode(GL_MODELVIEW);
          glPushMatrix();
          glLoadIdentity();

          sprintf(hud,"Fase %d",fase);
          glColor3f(fase==2?0.1f:1.0f,fase==2?0.1f:1.0f,fase==2?0.1f:1.0f);
          desenharTexto(hudX, hudY, hud);
          hudW = medirTextoBitmapPtBr(GLUT_BITMAP_HELVETICA_18, hud);
          starsX = hudX + (float)hudW + 11.0f;
          desenharEstrelasHud(starsX, hudY + 6.0f, 3, estrelasNestaFase);

          glPopMatrix();
          glMatrixMode(GL_PROJECTION);
            glPopMatrix();
            glMatrixMode(GL_MODELVIEW);
        }

        if (estadoAtual == PAUSADO) {
          
          desenharSobreposicaoPause();
        }
    }

    glutSwapBuffers();
}


void teclado(unsigned char k,int x,int y) {
    (void)x;
    (void)y;
    unsigned char normalized = (unsigned char)tolower(k);
    teclas[normalized]=true;
    if (menuProcessarTecla(k)) {
        return;
    }
    if ((k=='s'||k=='S')&&(estadoAtual==VITORIA||estadoAtual==FIM_DE_JOGO)) {
        bool wasGameOver = (estadoAtual == FIM_DE_JOGO);
        iniciarNovoJogo(wasGameOver ? "Novo jogo iniciado após game over" : "Novo jogo iniciado após vitória");
    } else if ((k=='m'||k=='M')&&(estadoAtual==VITORIA||estadoAtual==FIM_DE_JOGO)) {
        voltarAoMenuPrincipal();
    } else if ((k=='s'||k=='S')&&estadoAtual==JOGANDO) {
        soundStopAll();
        menuLimparEstadoPause();
        estadoAtual=PAUSADO;
        registrarHistorico("Jogo pausado");
    } else if ((k=='s'||k=='S')&&estadoAtual==PAUSADO) {
        menuLimparEstadoPause();
        estadoAtual=JOGANDO;
        registrarHistorico("Jogo despausado");
    }
    if (k=='p'||k=='P') salvarCaptura();
}


void tecladoSolto(unsigned char k,int x,int y) {
    (void)x;
    (void)y;
    unsigned char normalized = (unsigned char)tolower(k);
    teclas[normalized]=false;
}


void teclaEspecialPressionada(int k,int x,int y) {
    (void)x;
    (void)y;
    teclas_especiais[k]=true;
    if (k==GLUT_KEY_F11) {
        if (!telaCheia) { glutFullScreen(); telaCheia=true; }
        else { glutReshapeWindow(WIDTH,HEIGHT); glutPositionWindow(100,100); telaCheia=false; }
    }
}


void teclaEspecialSolta(int k,int x,int y)   {
    (void)x;
    (void)y;
    teclas_especiais[k]=false;
}


void redimensionar(int w,int h) {
    glViewport(0,0,w,h);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    gluOrtho2D(0,WIDTH,0,HEIGHT);
    glMatrixMode(GL_MODELVIEW);
}


int main(int argc, char** argv) {
    glutInit(&argc,argv);
    glutInitDisplayMode(GLUT_DOUBLE|GLUT_RGB|GLUT_MULTISAMPLE);
    glutInitWindowSize(WIDTH,HEIGHT);
    glutCreateWindow("PairFall");

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);

    texPlayer1=loadTexture("assets/Images/Frame 1 andando.png");
    texPlayer2=loadTexture("assets/Images/Frame 1 andando.png");
    texItemSuperPulo=loadTexture("assets/Images/item de pulo.png");

    animSetup(&p1Anim);
    animSetup(&p2Anim);
    animInit();
    soundInit();
    carregarFase(1);
    soundPlayLoop(SOUND_START);

    glutDisplayFunc(exibir);
    glutReshapeFunc(redimensionar);
    glutKeyboardFunc(teclado);
    glutKeyboardUpFunc(tecladoSolto);
    glutMouseFunc(cliqueMouse);
    glutMotionFunc(moverMouse);
    glutPassiveMotionFunc(moverMouse);
    glutSpecialFunc(teclaEspecialPressionada);
    glutSpecialUpFunc(teclaEspecialSolta);
    glutTimerFunc(0,atualizar,0);
    glutMainLoop();

    return 0;
}
