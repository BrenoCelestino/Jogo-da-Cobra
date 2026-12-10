#include <conio.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <windows.h>

#define LARGURA_TELA 40
#define ALTURA_TELA 20
#define ATRASO_FRAME_MS 100
#define PONTOS_POR_MACA 10
#define DURACAO_FRUTA_ESPECIAL 60

typedef struct No {
    int x;
    int y;
    struct No *anterior;
    struct No *proximo;
} No;

typedef struct {
    No *inicio;
    No *fim;
    bool cabecaNoInicio;
    int tamanho;
    int velX;
    int velY;
} Cobra;

typedef struct {
    int x;
    int y;
} Maca;

typedef struct {
    int x;
    int y;
    bool ativa;
    int movimentosRestantes;
    int tempoParaSurgir;
} FrutaEspecial;

static Cobra cobra;
static Maca maca;
static FrutaEspecial frutaEspecial;
static bool fimDeJogo = false;
static int pontuacao = 0;
static char bufferTela[ALTURA_TELA][LARGURA_TELA];
static HANDLE consoleSaida = NULL;

static void inicializarJogo(void);
static void finalizarJogo(void);
static No *criarNo(int x, int y);
static void inserirCabeca(int x, int y);
static void removerCauda(void);
static void liberarCobra(void);
static bool posicaoOcupadaPelaCobra(int x, int y);
static void gerarMaca(void);
static void gerarFrutaEspecial(void);
static void atualizarFrutaEspecial(void);
static void desenharTela(void);
static void lerEntrada(void);
static void inverterCobra(void);
static void atualizarCobra(void);

int main(void) {
    inicializarJogo();

    while (!fimDeJogo) {
        desenharTela();
        lerEntrada();
        atualizarCobra();
        atualizarFrutaEspecial();
        Sleep(ATRASO_FRAME_MS);
    }

    finalizarJogo();
    return 0;
}

static No *criarNo(int x, int y) {
    No *novo = (No *)malloc(sizeof(No));
    if (novo == NULL) {
        exit(1);
    }
    novo->x = x;
    novo->y = y;
    novo->anterior = NULL;
    novo->proximo = NULL;
    return novo;
}

static void inserirCabeca(int x, int y) {
    No *novo = criarNo(x, y);

    if (cobra.inicio == NULL) {
        cobra.inicio = novo;
        cobra.fim = novo;
    } else if (cobra.cabecaNoInicio) {
        novo->proximo = cobra.inicio;
        cobra.inicio->anterior = novo;
        cobra.inicio = novo;
    } else {
        novo->anterior = cobra.fim;
        cobra.fim->proximo = novo;
        cobra.fim = novo;
    }

    cobra.tamanho++;
}

static void removerCauda(void) {
    if (cobra.inicio == NULL) {
        return;
    }

    if (cobra.inicio == cobra.fim) {
        free(cobra.inicio);
        cobra.inicio = NULL;
        cobra.fim = NULL;
    } else if (cobra.cabecaNoInicio) {
        No *antigoFim = cobra.fim;
        cobra.fim = antigoFim->anterior;
        cobra.fim->proximo = NULL;
        free(antigoFim);
    } else {
        No *antigoInicio = cobra.inicio;
        cobra.inicio = antigoInicio->proximo;
        cobra.inicio->anterior = NULL;
        free(antigoInicio);
    }

    cobra.tamanho--;
}

static void liberarCobra(void) {
    No *atual = cobra.inicio;
    while (atual != NULL) {
        No *proximo = atual->proximo;
        free(atual);
        atual = proximo;
    }
    cobra.inicio = NULL;
    cobra.fim = NULL;
    cobra.tamanho = 0;
}

static bool posicaoOcupadaPelaCobra(int x, int y) {
    No *atual = cobra.inicio;
    while (atual != NULL) {
        if (atual->x == x && atual->y == y) {
            return true;
        }
        atual = atual->proximo;
    }
    return false;
}

static void inicializarJogo(void) {
    consoleSaida = GetStdHandle(STD_OUTPUT_HANDLE);

    CONSOLE_CURSOR_INFO infoCursor;
    if (GetConsoleCursorInfo(consoleSaida, &infoCursor)) {
        infoCursor.bVisible = FALSE;
        SetConsoleCursorInfo(consoleSaida, &infoCursor);
    }

    system("cls");
    srand((unsigned int)time(NULL));

    cobra.inicio = NULL;
    cobra.fim = NULL;
    cobra.cabecaNoInicio = true;
    cobra.tamanho = 0;
    cobra.velX = 1;
    cobra.velY = 0;

    inserirCabeca(LARGURA_TELA / 2, ALTURA_TELA / 2);

    for (int linha = 0; linha < ALTURA_TELA; linha++) {
        for (int coluna = 0; coluna < LARGURA_TELA; coluna++) {
            bool ehBorda = (linha == 0 || linha == ALTURA_TELA - 1 ||
                            coluna == 0 || coluna == LARGURA_TELA - 1);
            bufferTela[linha][coluna] = ehBorda ? '#' : ' ';
        }
    }

    frutaEspecial.ativa = false;
    frutaEspecial.movimentosRestantes = 0;
    frutaEspecial.tempoParaSurgir = 30 + rand() % 40;

    gerarMaca();
}

static void finalizarJogo(void) {
    liberarCobra();

    CONSOLE_CURSOR_INFO infoCursor;
    if (GetConsoleCursorInfo(consoleSaida, &infoCursor)) {
        infoCursor.bVisible = TRUE;
        SetConsoleCursorInfo(consoleSaida, &infoCursor);
    }

    printf("\nFim de Jogo! Pontuacao final: %d\n", pontuacao);
}

static void gerarMaca(void) {
    int x, y;
    do {
        x = rand() % (LARGURA_TELA - 2) + 1;
        y = rand() % (ALTURA_TELA - 2) + 1;
    } while (posicaoOcupadaPelaCobra(x, y) ||
             (frutaEspecial.ativa && x == frutaEspecial.x && y == frutaEspecial.y));

    maca.x = x;
    maca.y = y;
}

static void gerarFrutaEspecial(void) {
    int x, y;
    do {
        x = rand() % (LARGURA_TELA - 2) + 1;
        y = rand() % (ALTURA_TELA - 2) + 1;
    } while (posicaoOcupadaPelaCobra(x, y) || (x == maca.x && y == maca.y));

    frutaEspecial.x = x;
    frutaEspecial.y = y;
    frutaEspecial.ativa = true;
    frutaEspecial.movimentosRestantes = DURACAO_FRUTA_ESPECIAL;
}

static void atualizarFrutaEspecial(void) {
    if (frutaEspecial.ativa) {
        frutaEspecial.movimentosRestantes--;
        if (frutaEspecial.movimentosRestantes <= 0) {
            frutaEspecial.ativa = false;
            frutaEspecial.tempoParaSurgir = 30 + rand() % 40;
        }
    } else {
        frutaEspecial.tempoParaSurgir--;
        if (frutaEspecial.tempoParaSurgir <= 0) {
            gerarFrutaEspecial();
        }
    }
}

static void desenharTela(void) {
    for (int linha = 1; linha < ALTURA_TELA - 1; linha++) {
        for (int coluna = 1; coluna < LARGURA_TELA - 1; coluna++) {
            bufferTela[linha][coluna] = ' ';
        }
    }

    bufferTela[maca.y][maca.x] = '@';

    if (frutaEspecial.ativa) {
        bufferTela[frutaEspecial.y][frutaEspecial.x] = '$';
    }

    No *cabecaAtiva = cobra.cabecaNoInicio ? cobra.inicio : cobra.fim;
    No *atual = cobra.inicio;
    while (atual != NULL) {
        bufferTela[atual->y][atual->x] = (atual == cabecaAtiva) ? 'O' : 'o';
        atual = atual->proximo;
    }

    COORD origem = {0, 0};
    SetConsoleCursorPosition(consoleSaida, origem);

    for (int linha = 0; linha < ALTURA_TELA; linha++) {
        fwrite(bufferTela[linha], 1, LARGURA_TELA, stdout);
        putchar('\n');
    }

    printf("Pontuacao: %d   \n", pontuacao);
    fflush(stdout);
}

static void lerEntrada(void) {
    if (!_kbhit()) {
        return;
    }

    int tecla = _getch();

    switch (tecla) {
        case 'w':
        case 'W':
            if (cobra.velY == 0) {
                cobra.velX = 0;
                cobra.velY = -1;
            }
            break;

        case 's':
        case 'S':
            if (cobra.velY == 0) {
                cobra.velX = 0;
                cobra.velY = 1;
            }
            break;

        case 'a':
        case 'A':
            if (cobra.velX == 0) {
                cobra.velX = -1;
                cobra.velY = 0;
            }
            break;

        case 'd':
        case 'D':
            if (cobra.velX == 0) {
                cobra.velX = 1;
                cobra.velY = 0;
            }
            break;

        case 'q':
        case 'Q':
            fimDeJogo = true;
            break;

        default:
            break;
    }
}

static void inverterCobra(void) {
    cobra.cabecaNoInicio = !cobra.cabecaNoInicio;

    No *novaCabeca = cobra.cabecaNoInicio ? cobra.inicio : cobra.fim;
    No *pescoco = cobra.cabecaNoInicio ? novaCabeca->proximo : novaCabeca->anterior;

    if (pescoco != NULL) {
        cobra.velX = novaCabeca->x - pescoco->x;
        cobra.velY = novaCabeca->y - pescoco->y;
    } else {
        cobra.velX = -cobra.velX;
        cobra.velY = -cobra.velY;
    }
}

static void atualizarCobra(void) {
    No *cabeca = cobra.cabecaNoInicio ? cobra.inicio : cobra.fim;
    int proximaX = cabeca->x + cobra.velX;
    int proximaY = cabeca->y + cobra.velY;

    if (proximaX <= 0 || proximaX >= LARGURA_TELA - 1 ||
        proximaY <= 0 || proximaY >= ALTURA_TELA - 1) {
        fimDeJogo = true;
        return;
    }

    bool comeuMaca = (proximaX == maca.x && proximaY == maca.y);
    bool comeuEspecial = (frutaEspecial.ativa &&
                          proximaX == frutaEspecial.x &&
                          proximaY == frutaEspecial.y);

    No *cauda = cobra.cabecaNoInicio ? cobra.fim : cobra.inicio;
    No *atual = cobra.inicio;
    while (atual != NULL) {
        if (!(atual == cauda && !comeuMaca) &&
            atual->x == proximaX && atual->y == proximaY) {
            fimDeJogo = true;
            return;
        }
        atual = atual->proximo;
    }

    inserirCabeca(proximaX, proximaY);

    if (!comeuMaca) {
        removerCauda();
    } else {
        pontuacao += PONTOS_POR_MACA;
        gerarMaca();
    }

    if (comeuEspecial) {
        frutaEspecial.ativa = false;
        frutaEspecial.tempoParaSurgir = 30 + rand() % 40;
        inverterCobra();
    }
}
