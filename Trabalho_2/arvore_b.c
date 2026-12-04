#include <stdio.h>
#include <stdlib.h>
#include "arvore_b.h"

typedef struct {
    double chave;
    Destino dado;
} ItemB;

struct NoArvoreB {
    int n;               // chaves em uso
    int folha;
    ItemB* itens;        // capacidade 2t-1
    NoArvoreB** filhos;  // capacidade 2t (so em nos internos)
};

struct ArvoreB {
    NoArvoreB* raiz;
    int t;
    int splits;          // instrumentacao
    int altura;          // instrumentacao
    int total;
    long visitados_ultima;
};

static NoArvoreB* criar_no(int t, int folha) {
    NoArvoreB* x = (NoArvoreB*) malloc(sizeof(NoArvoreB));
    if (x == NULL) return NULL;
    x->n = 0;
    x->folha = folha;
    x->itens = (ItemB*) malloc((2 * t - 1) * sizeof(ItemB));
    x->filhos = folha ? NULL : (NoArvoreB**) calloc(2 * t, sizeof(NoArvoreB*));
    if (x->itens == NULL || (!folha && x->filhos == NULL)) {
        free(x->itens); free(x->filhos); free(x);
        return NULL;
    }
    return x;
}

ArvoreB* arvore_b_criar(int grau_minimo) {
    if (grau_minimo < 2) grau_minimo = 2;
    ArvoreB* a = (ArvoreB*) calloc(1, sizeof(ArvoreB));
    if (a == NULL) return NULL;
    a->t = grau_minimo;
    a->raiz = criar_no(a->t, 1);
    if (a->raiz == NULL) { free(a); return NULL; }
    a->altura = 1;
    return a;
}

// Divide o filho cheio pai->filhos[i] em dois nos; a mediana sobe para o pai.
static void dividir_filho(ArvoreB* a, NoArvoreB* pai, int i) {
    int t = a->t;
    NoArvoreB* y = pai->filhos[i];          // cheio: 2t-1 chaves
    NoArvoreB* z = criar_no(t, y->folha);   // recebera as t-1 maiores
    z->n = t - 1;

    for (int j = 0; j < t - 1; j++) z->itens[j] = y->itens[j + t];
    if (!y->folha)
        for (int j = 0; j < t; j++) z->filhos[j] = y->filhos[j + t];
    y->n = t - 1;

    for (int j = pai->n; j >= i + 1; j--) pai->filhos[j + 1] = pai->filhos[j];
    pai->filhos[i + 1] = z;
    for (int j = pai->n - 1; j >= i; j--) pai->itens[j + 1] = pai->itens[j];
    pai->itens[i] = y->itens[t - 1];        // mediana sobe
    pai->n++;

    a->splits++;                            // instrumentacao
}

static void inserir_nao_cheio(ArvoreB* a, NoArvoreB* x, ItemB item) {
    int i = x->n - 1;
    if (x->folha) {
        while (i >= 0 && item.chave < x->itens[i].chave) {
            x->itens[i + 1] = x->itens[i];
            i--;
        }
        x->itens[i + 1] = item;
        x->n++;
    } else {
        while (i >= 0 && item.chave < x->itens[i].chave) i--;
        i++;
        if (x->filhos[i]->n == 2 * a->t - 1) {
            dividir_filho(a, x, i);
            if (item.chave > x->itens[i].chave) i++;
        }
        inserir_nao_cheio(a, x->filhos[i], item);
    }
}

void arvore_b_inserir(ArvoreB* a, double custo, Destino d) {
    if (a == NULL) return;
    ItemB item;
    item.chave = custo;
    item.dado = d;

    NoArvoreB* r = a->raiz;
    if (r->n == 2 * a->t - 1) {             // raiz cheia: a arvore cresce em altura
        NoArvoreB* s = criar_no(a->t, 0);
        if (s == NULL) return;
        s->filhos[0] = r;
        a->raiz = s;
        a->altura++;
        dividir_filho(a, s, 0);
        inserir_nao_cheio(a, s, item);
    } else {
        inserir_nao_cheio(a, r, item);
    }
    a->total++;
}

Destino* arvore_b_buscar(ArvoreB* a, double custo) {
    if (a == NULL) return NULL;
    a->visitados_ultima = 0;
    NoArvoreB* x = a->raiz;
    while (x != NULL) {
        a->visitados_ultima++;
        int i = 0;
        while (i < x->n && custo > x->itens[i].chave) i++;
        if (i < x->n && custo == x->itens[i].chave) return &x->itens[i].dado;
        if (x->folha) return NULL;
        x = x->filhos[i];
    }
    return NULL;
}

Destino* arvore_b_minimo(ArvoreB* a) {
    if (a == NULL || a->total == 0) return NULL;
    NoArvoreB* x = a->raiz;
    while (!x->folha) x = x->filhos[0];
    return &x->itens[0].dado;
}

Destino* arvore_b_maximo(ArvoreB* a) {
    if (a == NULL || a->total == 0) return NULL;
    NoArvoreB* x = a->raiz;
    while (!x->folha) x = x->filhos[x->n];
    return &x->itens[x->n - 1].dado;
}

static void percorrer(ArvoreB* a, NoArvoreB* x, double mn, double mx, int usar_faixa,
                      int imprimir, int* contador) {
    a->visitados_ultima++;
    for (int i = 0; i < x->n; i++) {
        // O filho i so contem chaves <= itens[i].chave: se isso for < mn, pula.
        if (!x->folha && (!usar_faixa || x->itens[i].chave >= mn))
            percorrer(a, x->filhos[i], mn, mx, usar_faixa, imprimir, contador);
        if (usar_faixa && x->itens[i].chave > mx) return;  // o resto so tem chaves maiores
        if (!usar_faixa || x->itens[i].chave >= mn) {
            if (imprimir)
                printf("  Custo %-16.2f -> %s (ID: %s | Beneficio: %.2f)\n",
                       x->itens[i].chave, x->itens[i].dado.nome,
                       x->itens[i].dado.id, x->itens[i].dado.beneficio);
            (*contador)++;
        }
    }
    if (!x->folha) percorrer(a, x->filhos[x->n], mn, mx, usar_faixa, imprimir, contador);
}

int arvore_b_listar_ordenado(ArvoreB* a, int imprimir) {
    if (a == NULL) return 0;
    int c = 0;
    a->visitados_ultima = 0;
    percorrer(a, a->raiz, 0, 0, 0, imprimir, &c);
    return c;
}

int arvore_b_listar_intervalo(ArvoreB* a, double min, double max, int imprimir) {
    if (a == NULL || min > max) return 0;
    int c = 0;
    a->visitados_ultima = 0;
    percorrer(a, a->raiz, min, max, 1, imprimir, &c);
    return c;
}

int  arvore_b_splits(const ArvoreB* a)       { return a->splits; }
int  arvore_b_altura(const ArvoreB* a)       { return a->altura; }
int  arvore_b_total_chaves(const ArvoreB* a) { return a->total; }
long arvore_b_nos_visitados_ultima(const ArvoreB* a) { return a->visitados_ultima; }

void arvore_b_exibir_metricas(const ArvoreB* a) {
    printf("--- Metricas da Arvore B ---\n");
    printf("Grau minimo t: %d (de %d a %d chaves por no)\n", a->t, a->t - 1, 2 * a->t - 1);
    printf("Chaves: %d\n", a->total);
    printf("Operacoes de split: %d\n", a->splits);
    printf("Altura final: %d nivel(is)\n", a->altura);
}

static void desenhar(const NoArvoreB* x, int nivel) {
    printf("%*s[", nivel * 4, "");
    for (int i = 0; i < x->n; i++) printf("%s%.0f", i ? " | " : "", x->itens[i].chave);
    printf("]\n");
    if (!x->folha)
        for (int i = 0; i <= x->n; i++) desenhar(x->filhos[i], nivel + 1);
}

void arvore_b_exibir_estrutura(const ArvoreB* a) {
    printf("--- Estrutura da Arvore B (chaves = custo) ---\n");
    desenhar(a->raiz, 0);
}

// Retorna a profundidade das folhas (ou -1 se invalida); confere ordem e tamanhos.
static int validar(const ArvoreB* a, const NoArvoreB* x, int eh_raiz, double* menor_permitido,
                   double maior_permitido, int nivel) {
    int t = a->t;
    if (x->n > 2 * t - 1) return -1;
    if (!eh_raiz && x->n < t - 1) return -1;
    for (int i = 1; i < x->n; i++)
        if (x->itens[i - 1].chave > x->itens[i].chave) return -1;
    if (x->n > 0 && (x->itens[0].chave < *menor_permitido || x->itens[x->n - 1].chave > maior_permitido))
        return -1;
    if (x->folha) return nivel;

    int prof = -2;
    for (int i = 0; i <= x->n; i++) {
        double lo = (i == 0) ? *menor_permitido : x->itens[i - 1].chave;
        double hi = (i == x->n) ? maior_permitido : x->itens[i].chave;
        int p = validar(a, x->filhos[i], 0, &lo, hi, nivel + 1);
        if (p < 0) return -1;
        if (prof == -2) prof = p; else if (prof != p) return -1;   // folhas no mesmo nivel
    }
    return prof;
}

int arvore_b_valida(const ArvoreB* a) {
    double lo = -1e300;
    int prof = validar(a, a->raiz, 1, &lo, 1e300, 1);
    return prof == a->altura;
}

static void liberar_no(NoArvoreB* x) {
    if (x == NULL) return;
    if (!x->folha)
        for (int i = 0; i <= x->n; i++) liberar_no(x->filhos[i]);
    free(x->itens);
    free(x->filhos);
    free(x);
}

void arvore_b_liberar(ArvoreB* a) {
    if (a == NULL) return;
    liberar_no(a->raiz);
    free(a);
}
