#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "trie.h"

#define TRIE_ALFABETO 128   // todo o ASCII

struct NoTrie {
    NoTrie* filhos[TRIE_ALFABETO];
    int fim;        // 1 se um nome termina neste no
    Destino dado;   // so vale quando fim == 1
};

struct Trie {
    NoTrie* raiz;
    int total_nos;
    int palavras;
    long visitados_ultima;
    long visitados_total;
};

static NoTrie* novo_no(Trie* t) {
    NoTrie* n = (NoTrie*) calloc(1, sizeof(NoTrie));
    if (n != NULL) t->total_nos++;
    return n;
}

// Indice do caractere (minusculo) ou -1 se nao for ASCII.
static int indice_char(char c) {
    int u = tolower((unsigned char)c);
    return (u >= 0 && u < TRIE_ALFABETO) ? u : -1;
}

Trie* trie_criar(void) {
    Trie* t = (Trie*) calloc(1, sizeof(Trie));
    if (t == NULL) return NULL;
    t->raiz = novo_no(t);
    if (t->raiz == NULL) { free(t); return NULL; }
    return t;
}

int trie_inserir(Trie* t, const char* palavra, Destino d) {
    if (t == NULL || palavra == NULL || palavra[0] == '\0') return -1;
    for (const char* p = palavra; *p; p++)
        if (indice_char(*p) < 0) return -1;

    NoTrie* atual = t->raiz;
    for (const char* p = palavra; *p; p++) {
        int i = indice_char(*p);
        if (atual->filhos[i] == NULL) {
            atual->filhos[i] = novo_no(t);
            if (atual->filhos[i] == NULL) return -1;
        }
        atual = atual->filhos[i];
    }
    int nova = !atual->fim;
    atual->fim = 1;
    atual->dado = d;
    if (nova) t->palavras++;
    return nova;
}

// Desce pelo prefixo contando cada no visitado (a raiz conta como 1).
// Devolve o no onde o prefixo termina, ou NULL.
static NoTrie* descer(Trie* t, const char* s) {
    NoTrie* atual = t->raiz;
    t->visitados_ultima = 1;
    for (const char* p = s; *p; p++) {
        int i = indice_char(*p);
        if (i < 0 || atual->filhos[i] == NULL) { t->visitados_total += t->visitados_ultima; return NULL; }
        atual = atual->filhos[i];
        t->visitados_ultima++;
    }
    return atual;
}

Destino* trie_buscar(Trie* t, const char* palavra) {
    if (t == NULL || palavra == NULL) return NULL;
    t->visitados_ultima = 0;
    NoTrie* no = descer(t, palavra);
    if (no == NULL) return NULL;
    t->visitados_total += t->visitados_ultima;
    return no->fim ? &no->dado : NULL;
}

// Percorre a subarvore em ordem alfabetica coletando palavras.
static void coletar(Trie* t, NoTrie* no, Destino* res, int max, int* achados) {
    if (no->fim) {
        if (*achados < max) res[*achados] = no->dado;
        (*achados)++;
    }
    for (int i = 0; i < TRIE_ALFABETO; i++) {
        if (no->filhos[i] != NULL) {
            t->visitados_ultima++;            // instrumentacao: no percorrido
            coletar(t, no->filhos[i], res, max, achados);
        }
    }
}

int trie_buscar_prefixo(Trie* t, const char* prefixo, Destino* resultados, int max) {
    if (t == NULL || prefixo == NULL) return 0;
    NoTrie* no = descer(t, prefixo);
    if (no == NULL) return 0;
    int achados = 0;
    coletar(t, no, resultados, max, &achados);
    t->visitados_total += t->visitados_ultima;
    return achados;
}

long trie_nos_visitados_ultima(const Trie* t) { return t->visitados_ultima; }
long trie_nos_visitados_total(const Trie* t)  { return t->visitados_total; }
int  trie_total_nos(const Trie* t)            { return t->total_nos; }
int  trie_total_palavras(const Trie* t)       { return t->palavras; }

void trie_exibir_metricas(const Trie* t) {
    printf("--- Metricas da Trie ---\n");
    printf("Palavras: %d | Nos criados: %d\n", t->palavras, t->total_nos);
    printf("Nos visitados na ultima busca: %ld | Acumulado: %ld\n",
           t->visitados_ultima, t->visitados_total);
}

static void liberar_no(NoTrie* no) {
    if (no == NULL) return;
    for (int i = 0; i < TRIE_ALFABETO; i++) liberar_no(no->filhos[i]);
    free(no);
}

void trie_liberar(Trie* t) {
    if (t == NULL) return;
    liberar_no(t->raiz);
    free(t);
}
