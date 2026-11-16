/*
 * Jogo dos Pinos - pilha com lista encadeada (alocacao dinamica)
 * Compilar: gcc jogo_pinos_encadeado_v2.c -o jogo_pinos_encadeado_v2
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

#define COLUNAS     4
#define CORES       4
#define REPETICAO   3
#define ALTURA      4
#define CANTOS_MAX  2


typedef struct No {
    int cor;
    struct No *abaixo;
} No;

typedef struct {
    No *topo;
    int tam;
    int limite;
} Pilha;

static Pilha *pilha_nova(int limite) {
    Pilha *p = malloc(sizeof *p);
    if (!p) return NULL;
    p->topo = NULL;
    p->tam = 0;
    p->limite = limite;
    return p;
}

static int pilha_vazia(const Pilha *p) { return p->tam == 0; }
static int pilha_cheia(const Pilha *p) { return p->tam >= p->limite; }

static void pilha_esvazia(Pilha *p) {
    while (p->topo) {
        No *n = p->topo;
        p->topo = n->abaixo;
        free(n);
    }
    p->tam = 0;
}

static void pilha_libera(Pilha *p) {
    if (!p) return;
    pilha_esvazia(p);
    free(p);
}

static int empilhar(Pilha *p, int cor) {
    No *n;
    if (pilha_cheia(p)) return 0;
    n = malloc(sizeof *n);
    if (!n) return 0;
    n->cor = cor;
    n->abaixo = p->topo;
    p->topo = n;
    p->tam++;
    return 1;
}

static void transferir_topo(Pilha *de, Pilha *para) {
    No *n = de->topo;
    de->topo = n->abaixo;
    de->tam--;
    n->abaixo = para->topo;
    para->topo = n;
    para->tam++;
}

static int cor_no_nivel(const Pilha *p, int nivel) {
    const No *n = p->topo;
    int passos = p->tam - 1 - nivel;
    if (nivel < 0 || nivel >= p->tam) return 0;
    while (passos-- > 0) n = n->abaixo;
    return n->cor;
}


typedef struct {
    Pilha **locais;
    int total;
    int jogadas;
} Mesa;

static void mesa_libera(Mesa *m) {
    int i;
    if (!m) return;
    if (m->locais) {
        for (i = 0; i < m->total; i++) pilha_libera(m->locais[i]);
        free(m->locais);
    }
    free(m);
}

static int embaralha(Mesa *m) {
    int restante[CORES + 1];
    int i, c, cor;

    for (i = 0; i < m->total; i++) pilha_esvazia(m->locais[i]);
    for (c = 1; c <= CORES; c++) restante[c] = REPETICAO;

    for (i = 0; i < CORES * REPETICAO; i++) {
        do {
            cor = rand() % CORES + 1;
        } while (restante[cor] == 0);
        restante[cor]--;
        if (!empilhar(m->locais[i / REPETICAO], cor)) return 0;
    }
    return 1;
}

static int mesa_venceu(const Mesa *m) {
    int i, k;

    for (i = COLUNAS; i < m->total; i++)
        if (!pilha_vazia(m->locais[i])) return 0;

    for (i = 0; i < COLUNAS; i++) {
        const Pilha *p = m->locais[i];
        int base;
        if (pilha_vazia(p)) continue;
        if (p->tam != REPETICAO) return 0;
        base = cor_no_nivel(p, 0);
        for (k = 1; k < p->tam; k++)
            if (cor_no_nivel(p, k) != base) return 0;
    }
    return 1;
}

static Mesa *mesa_nova(int ncantos) {
    int i;
    Mesa *m = calloc(1, sizeof *m);
    if (!m) return NULL;

    m->total = COLUNAS + ncantos;
    m->locais = calloc(m->total, sizeof *m->locais);
    if (!m->locais) { mesa_libera(m); return NULL; }

    for (i = 0; i < m->total; i++) {
        m->locais[i] = pilha_nova(i < COLUNAS ? ALTURA : 1);
        if (!m->locais[i]) { mesa_libera(m); return NULL; }
    }

    do {
        if (!embaralha(m)) { mesa_libera(m); return NULL; }
    } while (mesa_venceu(m));

    return m;
}


static const char  SIGLA[CORES + 1]    = "-RGBY";
static const char *NOME_COR[CORES + 1] = {"", "Vermelho", "Verde", "Azul", "Amarelo"};
static const char *FUNDO[CORES + 1]    = {"", "\x1b[41;97m", "\x1b[42;30m",
                                          "\x1b[44;97m", "\x1b[43;30m"};
#define FIM_COR "\x1b[0m"

static int com_cores = 1;

static void desenha_pino(int cor) {
    if (cor == 0)        printf("  _  ");
    else if (com_cores)  printf("%s  %c  %s", FUNDO[cor], SIGLA[cor], FIM_COR);
    else                 printf("( %c )", SIGLA[cor]);
}

static void desenha_mesa(const Mesa *m, long seg) {
    int nivel, i;
    int ncantos = m->total - COLUNAS;

    printf("\n ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n");
    printf("  >> Jogadas: %d   |   Cronometro: %02ld:%02ld\n", m->jogadas, seg / 60, seg % 60);
    printf(" ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n\n");

    if (ncantos > 0) {
        printf("  Cantos livres:  ");
        for (i = 0; i < ncantos; i++) {
            printf("[T%d] ", i + 1);
            desenha_pino(cor_no_nivel(m->locais[COLUNAS + i], 0));
            printf("   ");
        }
        printf("\n\n");
    }

    for (nivel = ALTURA - 1; nivel >= 0; nivel--) {
        printf("    ");
        for (i = 0; i < COLUNAS; i++) {
            desenha_pino(cor_no_nivel(m->locais[i], nivel));
            printf("   ");
        }
        printf("\n");
    }

    printf("    ");
    for (i = 0; i < COLUNAS; i++) printf("=====   ");
    printf("\n    ");
    for (i = 0; i < COLUNAS; i++) printf(" [%d]    ", i + 1);
    printf("\n\n");

    printf("  Legenda: ");
    for (i = 1; i <= CORES; i++) printf("%c -> %s%s", SIGLA[i], NOME_COR[i], i < CORES ? " | " : "");
    printf("\n\n");
}

static void mostra_ajuda(void) {
    printf("\n --------------- INSTRUCOES ---------------\n");
    printf("  * Escreva a origem e o destino separados por espaco.\n");
    printf("      exemplo: 1 3   (leva o pino do topo da pilha 1 para a 3)\n");
    printf("  * Os cantos livres se chamam T1 e T2.\n");
    printf("      exemplo: 2 T1  ou  T1 4\n");
    printf("  * Digite 'ajuda' para rever estas instrucoes e 'sair' para desistir.\n");
    printf("  * Para ganhar, deixe cada pilha com os %d pinos de uma mesma cor.\n", REPETICAO);
    printf(" ------------------------------------------\n\n");
}


static int indice_local(const Mesa *m, const char *s, const char **erro) {
    size_t len = strlen(s);

    if (len == 1 && s[0] >= '1' && s[0] < '1' + COLUNAS)
        return s[0] - '1';

    if (len == 2 && toupper((unsigned char)s[0]) == 'T' &&
        s[1] >= '1' && s[1] < '1' + CANTOS_MAX) {
        int idx = COLUNAS + (s[1] - '1');
        if (idx >= m->total) {
            *erro = "Este canto nao existe na dificuldade escolhida.";
            return -1;
        }
        return idx;
    }

    *erro = "Local desconhecido. Use 1 a 4 (pilhas) ou T1 / T2 (cantos).";
    return -1;
}

static int jogar(Mesa *m, const char *txt_o, const char *txt_d) {
    const char *erro = NULL;
    int io = indice_local(m, txt_o, &erro);
    int id;

    if (io < 0) { printf("  [!] %s\n", erro); return 0; }
    id = indice_local(m, txt_d, &erro);
    if (id < 0) { printf("  [!] %s\n", erro); return 0; }

    if (io == id)                     { printf("  [!] Escolha locais diferentes.\n");             return 0; }
    if (pilha_vazia(m->locais[io]))   { printf("  [!] Nao ha pino para tirar de la.\n");          return 0; }
    if (pilha_cheia(m->locais[id]))   { printf("  [!] O local de destino ja esta lotado.\n");     return 0; }

    transferir_topo(m->locais[io], m->locais[id]);
    m->jogadas++;
    return 1;
}


static const int CANTOS_DO_NIVEL[4] = {0, 2, 1, 0};

static int pergunta_nivel(void) {
    char linha[64];
    int n;

    for (;;) {
        printf("Selecione a dificuldade:\n");
        printf("  [1] Facil    - 4 pilhas e 2 cantos livres\n");
        printf("  [2] Medio    - 4 pilhas e 1 canto livre\n");
        printf("  [3] Dificil  - 4 pilhas e nenhum canto\n");
        printf("Dificuldade > ");
        if (!fgets(linha, sizeof linha, stdin)) exit(0);
        n = atoi(linha);
        if (n >= 1 && n <= 3) return n;
        printf("  [!] Digite 1, 2 ou 3.\n\n");
    }
}

static int partida(void) {
    char linha[128];
    char *pal[3];
    int nivel = pergunta_nivel();
    Mesa *mesa = mesa_nova(CANTOS_DO_NIVEL[nivel]);
    time_t t0;
    int desistiu = 0;

    if (!mesa) {
        fprintf(stderr, "Falha: nao foi possivel alocar memoria.\n");
        return 1;
    }

    mostra_ajuda();
    t0 = time(NULL);

    while (!mesa_venceu(mesa) && !desistiu) {
        int qtd = 0;
        char *tok;

        desenha_mesa(mesa, (long)difftime(time(NULL), t0));
        printf("Sua jogada > ");

        if (!fgets(linha, sizeof linha, stdin)) { desistiu = 1; break; }

        for (tok = strtok(linha, " \t\r\n"); tok; tok = strtok(NULL, " \t\r\n")) {
            if (qtd < 3) pal[qtd] = tok;
            qtd++;
        }

        if (qtd == 0) continue;
        if (qtd == 1) {
            if (strcmp(pal[0], "sair") == 0)  { desistiu = 1; break; }
            if (strcmp(pal[0], "ajuda") == 0) { mostra_ajuda(); continue; }
            printf("  [!] Faltou informar origem e destino.\n");
            continue;
        }
        if (qtd > 2) { printf("  [!] Sao necessarios apenas dois locais: origem e destino.\n"); continue; }

        jogar(mesa, pal[0], pal[1]);
    }

    if (desistiu) {
        printf("\n  Partida abandonada.\n");
    } else {
        long seg = (long)difftime(time(NULL), t0);
        desenha_mesa(mesa, seg);
        printf("  ##############################################\n");
        printf("  #   VITORIA! Todas as cores foram separadas!  #\n");
        printf("  ##############################################\n");
        printf("  Total de jogadas: %d\n", mesa->jogadas);
        printf("  Tempo final:      %02ld:%02ld\n\n", seg / 60, seg % 60);
    }

    mesa_libera(mesa);
    return 0;
}

int main(void) {
    char resp[16];

    srand((unsigned)time(NULL));

    printf("\n  ***************************************\n");
    printf("  *         J O G O   D O S   P I N O S  *\n");
    printf("  *   Trabalho de Estrutura de Dados     *\n");
    printf("  *      (pilhas / lista encadeada)      *\n");
    printf("  ***************************************\n\n");

    do {
        if (partida() != 0) return 1;

        printf("Deseja jogar outra partida? (s/n) > ");
        if (!fgets(resp, sizeof resp, stdin)) break;
        printf("\n");
    } while (tolower((unsigned char)resp[0]) == 's');

    printf("Obrigado por jogar! Ate logo.\n");
    return 0;
}