# 🎮 Pairfall — Jogo cooperativo de plataforma para dois jogadores

> Jogo 2D desenvolvido em linguagem C com OpenGL/GLUT, no qual dois jogadores precisam cooperar, superar obstáculos e alcançar o objetivo de cada fase.

## Apresentação do projeto

O **Pairfall** é um jogo de plataforma cooperativo local para dois jogadores. Cada participante controla um personagem na mesma tela e precisa atravessar o cenário, evitar armadilhas e trabalhar em conjunto para concluir as fases.

O projeto foi desenvolvido em **C**, utilizando **OpenGL e FreeGLUT** para renderização e interação, com recursos de animação, efeitos sonoros, menus e registro do histórico das partidas.

## O problema e a proposta

A proposta do Pairfall é oferecer uma experiência simples e divertida de cooperação entre dois jogadores. Em vez de avançar individualmente, os participantes precisam coordenar seus movimentos e chegar juntos ao objetivo, tornando a comunicação e o trabalho em equipe parte central da jogabilidade.

## Funcionalidades

- **Modo cooperativo local:** dois jogadores compartilham a mesma tela e participam da mesma partida.
- **Movimentação e física:** deslocamento horizontal, pulo, gravidade e colisões com elementos do cenário.
- **Fases:** cenários com plataformas, obstáculos e desafios diferentes.
- **Super pulo:** item coletável que concede um impulso de salto mais alto.
- **Armadilhas e obstáculos:** elementos que exigem atenção e precisão durante o percurso.
- **Menus interativos:** tela inicial, opções, créditos e navegação pelos menus.
- **Pausa:** permite pausar e retomar a partida, reiniciar ou voltar ao menu.
- **Áudio:** músicas de fundo e efeitos sonoros para ações, coleta de item, morte, vitória e derrota.
- **Animações:** sprites para estados parado, andando e pulando.
- **Pontuação por fase:** acompanhamento de mortes e estrelas obtidas.
- **Histórico:** registro de eventos da partida em `historico_jogo.txt`.
- **Capturas de tela:** possibilidade de salvar imagens da execução do jogo.

## Como jogar

O jogo é para **dois jogadores no mesmo computador**.

| Ação | Jogador 1 | Jogador 2 |
| --- | --- | --- |
| Mover para a esquerda | `A` | `←` |
| Mover para a direita | `D` | `→` |
| Pular | `W` | `↑` |

### Teclas adicionais

| Tecla | Ação |
| --- | --- |
| `S` | Pausar ou continuar a partida; nas telas de vitória/derrota, iniciar um novo jogo |
| `M` | Voltar ao menu principal nas telas de vitória/derrota |
| `P` | Salvar uma captura de tela |
| `F11` | Alternar entre tela cheia e janela |

Os menus também podem ser utilizados pelos controles apresentados na própria interface.

## Tecnologias utilizadas

| Tecnologia / recurso | Utilização |
| --- | --- |
| Linguagem C | Lógica principal, regras e estrutura do jogo |
| OpenGL | Renderização gráfica 2D |
| FreeGLUT / GLUT | Janela, entrada do teclado, mouse e temporização |
| `stb_image.h` | Carregamento de imagens e texturas |
| Windows API | Recursos específicos de execução no Windows |
| MCI / WinMM | Reprodução e controle de áudio no Windows |

## Requisitos

- Windows
- Compilador C compatível com MinGW/GCC
- FreeGLUT e bibliotecas OpenGL
- Arquivos de imagem e áudio presentes na pasta `assets/`

O pacote do projeto inclui os arquivos de cabeçalho e biblioteca do FreeGLUT (`include/` e `lib/`), além da DLL `freeglut.dll`. A configuração de compilação pode variar conforme a instalação do MinGW e do ambiente utilizado.

## Como executar

### Opção 1 — Executável incluído

1. Extraia a pasta do projeto mantendo a estrutura de diretórios.
2. Entre na pasta `Pairfall sem comentarios`.
3. Execute `main.exe`.

**Importante:** mantenha `freeglut.dll`, `assets/`, `historico_jogo.txt` e os demais arquivos junto ao executável. Os caminhos dos recursos são relativos à pasta de execução.

### Opção 2 — Compilar o código-fonte

Abra o projeto no Visual Studio Code ou em outro ambiente configurado com MinGW/GCC e FreeGLUT.

Os arquivos principais são:

- `main.c`
- `menus.c`
- `anim.c`
- `sound.c`

A compilação deve incluir os arquivos `.c`, os diretórios de cabeçalho e a biblioteca FreeGLUT, além das bibliotecas de sistema utilizadas pelo projeto. Um exemplo de comando para um ambiente MinGW com FreeGLUT instalado e configurado é:

```bash
gcc main.c menus.c anim.c sound.c -o main.exe -Iinclude -Llib -lfreeglut -lopengl32 -lglu32 -lwinmm -lgdi32 -luser32 -lshell32
```

Caso sua instalação do FreeGLUT/MinGW esteja em outro local, ajuste os caminhos `-I` e `-L` conforme necessário. A DLL do FreeGLUT também precisa estar acessível pelo Windows, por exemplo, na mesma pasta do executável.

## Estrutura do projeto

```text
Pairfall/
├── .vscode/
│   ├── c_cpp_properties.json
│   ├── launch.json
│   └── tasks.json
├── assets/
│   ├── Images/              # Sprites e imagens dos personagens/itens
│   └── sounds/              # Músicas e efeitos sonoros
├── include/
│   └── GL/                  # Cabeçalhos do FreeGLUT/GLUT
├── lib/
│   └── freeglut.lib         # Biblioteca FreeGLUT
├── output/                  # Diretório de saída
├── screenshots/             # Capturas de tela
├── anim.c                   # Sistema de animação
├── anim.h
├── main.c                   # Lógica principal, fases e jogabilidade
├── menus.c                  # Menus, pausa e configurações
├── menus.h
├── sound.c                  # Reprodução e controle de áudio
├── sound.h
├── stb_image.h              # Biblioteca de carregamento de imagens
├── freeglut.dll
├── main.exe                 # Executável incluído
└── historico_jogo.txt       # Histórico de eventos
```

## Organização do código

- **`main.c`:** controla o loop do jogo, estados da partida, jogadores, física, colisões, fases, HUD e histórico.
- **`menus.c`:** implementa os menus, créditos, configurações de áudio e opções de pausa.
- **`anim.c`:** carrega as imagens e atualiza as animações dos personagens.
- **`sound.c`:** gerencia músicas, efeitos sonoros, volume e silenciamento.
- **Arquivos `.h`:** disponibilizam as declarações e estruturas compartilhadas entre os módulos.
