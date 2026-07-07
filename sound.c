
#include "sound.h"

#include <stdio.h>
#include <string.h>
#include <windows.h>
#include <mmsystem.h>




typedef struct {
    const char* path;      
    const char* alias;     
    bool loop;             
    bool warnedMissing;    
    bool loaded;           
    bool useMci;           
    bool formatChecked;    
    bool isWave;           
    bool persistentLoop;   
    bool mciLoopRunning;   
    bool muted;            
} ConfigSom;

static ConfigSom sons[SOUND_COUNT] = {
    [SOUND_START] = {
        .path = "assets/sounds/inicio.mp3",
        .alias = "snd_start",
        .persistentLoop = true
    },
    [SOUND_MAP1] = {
        .path = "assets/sounds/map1.mp3",
        .alias = "bg_map1",
        .persistentLoop = true
    },
    [SOUND_MAP2] = {
        .path = "assets/sounds/Musica map2.mp3",
        .alias = "bg_map2",
        .persistentLoop = true
    },
    [SOUND_DEATH] = {
        .path = "assets/sounds/morte.wav"
    },
    [SOUND_PICKUP] = {
        .path = "assets/sounds/item.mp3",
        .alias = "snd_pickup"
    },
    [SOUND_SAW] = {
        .path = "assets/sounds/makitaa.mp3",
        .alias = "sound_saw",
        .persistentLoop = true
    },
    [SOUND_GAME_OVER] = {
        .path = "assets/sounds/derrota.mp3",
        .alias = "snd_gameover"
    },
    [SOUND_VICTORY] = {
        .path = "assets/sounds/vitoria.mp3",
        .alias = "snd_victory"
    }
};
static int volumeSom = 80; 


static bool volumeAudivel(void) {
    return volumeSom > 0;
}


static bool somConfigurado(SoundId id) {
    return id >= 0 && id < SOUND_COUNT && sons[id].path && sons[id].path[0];
}


static bool arquivoExisteNoDisco(const char* path) {
    DWORD atributos;

    if (!path || !path[0]) return false;
    atributos = GetFileAttributesA(path);
    return atributos != INVALID_FILE_ATTRIBUTES && !(atributos & FILE_ATTRIBUTE_DIRECTORY);
}


static const char* caminhoSomAtivo(SoundId id) {
    if (id < 0 || id >= SOUND_COUNT) return "";
    if (!somConfigurado(id)) return "";
    if (arquivoExisteNoDisco(sons[id].path)) return sons[id].path;
    return "";
}


static void definirVolumeMci(SoundId id, int volume) {
    char comando[128]; 
    int volumeMci;     

    if (id < 0 || id >= SOUND_COUNT) return;
    if (!sons[id].useMci) return;

    if (volume < 0) volume = 0;
    if (volume > 100) volume = 100;
    volumeMci = volume * 10;
    sprintf(comando, "setaudio %s volume to %d", sons[id].alias, volumeMci);
    mciSendStringA(comando, NULL, 0, NULL);
}


static void aplicarVolumeSom(SoundId id) {
    int volumeAplicado; 

    if (id < 0 || id >= SOUND_COUNT) return;
    if (!sons[id].useMci) return;

    volumeAplicado = sons[id].muted ? 0 : volumeSom;
    definirVolumeMci(id, volumeAplicado);
}


static bool somPodeTocar(SoundId id) {
    if (id < 0 || id >= SOUND_COUNT) return false;
    if (!somConfigurado(id)) return false;
    if (arquivoExisteNoDisco(sons[id].path)) return true;

    if (!sons[id].warnedMissing) {
        printf("Som não encontrado: %s\n", sons[id].path);
        sons[id].warnedMissing = true;
    }
    return false;
}


static bool arquivoComecaCom(SoundId id, const char* texto) {
    FILE* arquivo;             
    char buffer[4] = {0};      
    size_t tamanhoDesejado = strlen(texto);

    if (tamanhoDesejado > sizeof(buffer)) return false;
    arquivo = fopen(caminhoSomAtivo(id), "rb");
    if (!arquivo) return false;
    fread(buffer, 1, tamanhoDesejado, arquivo);
    fclose(arquivo);

    return memcmp(buffer, texto, tamanhoDesejado) == 0;
}


static bool somEhWave(SoundId id) {
    if (id < 0 || id >= SOUND_COUNT) return false;

    if (!sons[id].formatChecked) {
        sons[id].isWave = arquivoComecaCom(id, "RIFF");
        sons[id].formatChecked = true;
    }

    return sons[id].isWave;
}


static bool carregarSomMci(SoundId id) {
    char caminhoCompleto[MAX_PATH]; 
    char comando[MAX_PATH + 96];    
    char comandoFallback[MAX_PATH + 96]; 
    MCIERROR erro;                  

    if (sons[id].loaded) return true;
    if (!sons[id].alias || !sons[id].alias[0]) return false;
    
    GetFullPathNameA(caminhoSomAtivo(id), MAX_PATH, caminhoCompleto, NULL);

    sprintf(comando, "open \"%s\" type mpegvideo alias %s", caminhoCompleto, sons[id].alias);
    erro = mciSendStringA(comando, NULL, 0, NULL);
    if (erro != 0) {
        
        sprintf(comandoFallback, "open \"%s\" alias %s", caminhoCompleto, sons[id].alias);
        erro = mciSendStringA(comandoFallback, NULL, 0, NULL);
    }
    if (erro != 0) {
        char msg[256];
        mciGetErrorStringA(erro, msg, sizeof(msg));
        printf("Falha ao abrir som %s: %s\n", caminhoSomAtivo(id), msg);
        return false;
    }

    sons[id].loaded = true;
    sons[id].useMci = true;
    aplicarVolumeSom(id);
    return true;
}


static void tocarSomMci(SoundId id, bool loop) {
    char comando[128]; 
    if (!carregarSomMci(id)) return;

    sprintf(comando, "seek %s to start", sons[id].alias);
    mciSendStringA(comando, NULL, 0, NULL);

    sprintf(comando, "play %s%s", sons[id].alias, loop ? " repeat" : "");
    mciSendStringA(comando, NULL, 0, NULL);
}


static void iniciarLoopPersistenteMci(SoundId id) {
    char comando[128];

    if (!carregarSomMci(id)) return;
    if (sons[id].mciLoopRunning) return;

    sons[id].muted = true;
    aplicarVolumeSom(id);

    sprintf(comando, "seek %s to start", sons[id].alias);
    mciSendStringA(comando, NULL, 0, NULL);

    sprintf(comando, "play %s repeat", sons[id].alias);
    mciSendStringA(comando, NULL, 0, NULL);

    sons[id].mciLoopRunning = true;
}


void soundInit(void) {
    int i;

    for (i = 0; i < SOUND_COUNT; i++) {
        SoundId id = (SoundId)i;

        if (!somPodeTocar(id)) continue;

        
        if (!somEhWave(id)) {
            carregarSomMci(id);
            if (sons[id].persistentLoop) {
                iniciarLoopPersistenteMci(id);
            }
        }
    }
}


void soundPlay(SoundId id) {
    if (!somPodeTocar(id)) return;

    if (!somEhWave(id)) {
        tocarSomMci(id, false);
        return;
    }

    if (!volumeAudivel()) return;
    PlaySoundA(caminhoSomAtivo(id), NULL, SND_FILENAME | SND_ASYNC | SND_NODEFAULT);
}


void soundPlayLoop(SoundId id) {
    if (!somPodeTocar(id)) return;
    if (sons[id].loop) return;

    if (!somEhWave(id)) {
        if (sons[id].persistentLoop) {
            
            iniciarLoopPersistenteMci(id);
            sons[id].loop = true;
            sons[id].muted = false;
            aplicarVolumeSom(id);
            return;
        }

        if (!carregarSomMci(id)) return;
        sons[id].loop = true;
        sons[id].muted = false;
        tocarSomMci(id, true);
        return;
    }

    sons[id].loop = true;
    if (!volumeAudivel()) {
        sons[id].loop = false;
        PlaySoundA(NULL, NULL, 0);
        return;
    }
    PlaySoundA(caminhoSomAtivo(id), NULL, SND_FILENAME | SND_ASYNC | SND_LOOP | SND_NODEFAULT);
}


void soundStopLoop(SoundId id) {
    char comando[128]; 
    if (id < 0 || id >= SOUND_COUNT) return;
    if (!sons[id].loop) return;

    sons[id].loop = false;
    if (sons[id].useMci) {
        if (sons[id].persistentLoop && sons[id].mciLoopRunning) {
            sons[id].muted = true;
            aplicarVolumeSom(id);
            return;
        }

        sprintf(comando, "stop %s", sons[id].alias);
        mciSendStringA(comando, NULL, 0, NULL);
        sprintf(comando, "seek %s to start", sons[id].alias);
        mciSendStringA(comando, NULL, 0, NULL);
        return;
    }

    PlaySoundA(NULL, NULL, 0);
}


void soundStopAll(void) {
    int i;
    for (i = 0; i < SOUND_COUNT; i++) {
        if (sons[i].useMci) {
            if (sons[i].persistentLoop && sons[i].mciLoopRunning) {
                
                sons[i].muted = true;
                aplicarVolumeSom((SoundId)i);
            } else {
                char comando[128];
                sprintf(comando, "stop %s", sons[i].alias);
                mciSendStringA(comando, NULL, 0, NULL);
                sprintf(comando, "seek %s to start", sons[i].alias);
                mciSendStringA(comando, NULL, 0, NULL);
            }
        }
        sons[i].loop = false;
    }
    PlaySoundA(NULL, NULL, 0);
}


void soundSetVolume(int volume) {
    int i;
    if (volume < 0) volume = 0;
    if (volume > 100) volume = 100;
    volumeSom = volume;

    for (i = 0; i < SOUND_COUNT; i++) {
        aplicarVolumeSom((SoundId)i);
    }

    if (!volumeAudivel()) {
        PlaySoundA(NULL, NULL, 0);
    }
}


int soundGetVolume(void) {
    return volumeSom;
}
