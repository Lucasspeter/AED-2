#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "grafo.h"
#include "util.h"

Grafo* grafo_criar(void) {
    return (Grafo*) calloc(1, sizeof(Grafo));
}

void grafo_liberar(Grafo* g) {
    if (g == NULL) return;
    for (int i = 0; i < g->n; i++) {
        Aresta* e = g->adj[i];
        while (e != NULL) { Aresta* p = e->prox; free(e); e = p; }
    }
    free(g);
}

int grafo_indice(const Grafo* g, const char* id) {
    for (int i = 0; i < g->n; i++)
        if (strcmp(g->ids[i], id) == 0) return i;
    return -1;
}

int grafo_adicionar_vertice(Grafo* g, const char* id) {
    int i = grafo_indice(g, id);
    if (i >= 0) return i;
    if (g->n >= MAX_V) return -1;
    strncpy(g->ids[g->n], id, sizeof(g->ids[0]) - 1);
    g->ids[g->n][sizeof(g->ids[0]) - 1] = '\0';
    g->adj[g->n] = NULL;
    return g->n++;
}

int grafo_adicionar_aresta(Grafo* g, int u, int v, double custo, int capacidade) {
    if (g == NULL || u < 0 || v < 0 || u >= g->n || v >= g->n) return 0;
    if (custo < 0 || capacidade < 0) return 0;
    Aresta* nova = (Aresta*) malloc(sizeof(Aresta));
    if (nova == NULL) return 0;
    nova->destino = v;
    nova->custo = custo;
    nova->capacidade = capacidade;
    nova->prox = NULL;
    // insere no FIM para preservar a ordem do arquivo (resultados deterministicos)
    if (g->adj[u] == NULL) g->adj[u] = nova;
    else {
        Aresta* p = g->adj[u];
        while (p->prox != NULL) p = p->prox;
        p->prox = nova;
    }
    g->num_arestas++;
    return 1;
}

static int comparar_ids(const void* a, const void* b) {
    return strcmp(*(char* const*)a, *(char* const*)b);
}

int grafo_adicionar_destinos(Grafo* g, TabelaHash* th) {
    const char* ids[MAX_V];
    int qtd = 0;
    for (int i = 0; i < th->capacidade; i++)
        for (No* p = th->vetor[i]; p != NULL; p = p->proximo) {
            if (qtd >= MAX_V) {
                printf("Aviso: mais de %d destinos; os excedentes ficam fora da rede.\n", MAX_V);
                goto ordenar;
            }
            ids[qtd++] = p->dado.id;
        }
ordenar:
    qsort(ids, qtd, sizeof(ids[0]), comparar_ids);
    for (int i = 0; i < qtd; i++) grafo_adicionar_vertice(g, ids[i]);
    return qtd;
}

static int converter_real(const char* s, double* out) {
    if (s[0] == '\0') return 0;
    char* fim;
    *out = strtod(s, &fim);
    return *fim == '\0';
}

int grafo_carregar_csv(Grafo* g, TabelaHash* th, const char* arquivo) {
    FILE* f = fopen(arquivo, "r");
    if (f == NULL) {
        printf("Erro: Nao foi possivel abrir o arquivo %s!\n", arquivo);
        return -1;
    }
    char linha[512];
    int inseridas = 0, ignoradas = 0, numero = 1;
    if (fgets(linha, sizeof linha, f) == NULL) { fclose(f); return 0; }   // cabecalho

    while (fgets(linha, sizeof linha, f) != NULL) {
        numero++;
        char* c[5];
        int nc = dividir_csv(linha, c, 5);
        if (nc == 1 && c[0][0] == '\0') continue;
        if (c[0][0] == '#') continue;

        double custo = 1.0, cap = 0.0, bidir = 0.0;
        int ok = nc >= 2 && c[0][0] != '\0' && c[1][0] != '\0';
        if (ok && nc >= 3 && c[2][0] != '\0') ok = converter_real(c[2], &custo) && custo >= 0;
        if (ok && nc >= 4 && c[3][0] != '\0') ok = converter_real(c[3], &cap) && cap >= 0;
        if (ok && nc >= 5 && c[4][0] != '\0') ok = converter_real(c[4], &bidir);
        if (ok && th != NULL)
            ok = buscar_por_id(th, c[0]) != NULL && buscar_por_id(th, c[1]) != NULL;
        if (!ok) {
            printf("Aviso: linha %d de %s ignorada (dados invalidos ou destino inexistente).\n",
                   numero, arquivo);
            ignoradas++;
            continue;
        }
        int u = grafo_adicionar_vertice(g, c[0]);
        int v = grafo_adicionar_vertice(g, c[1]);
        if (u < 0 || v < 0) { printf("Aviso: limite de %d vertices atingido.\n", MAX_V); ignoradas++; continue; }

        if (grafo_adicionar_aresta(g, u, v, custo, (int)cap)) inseridas++;
        if (bidir != 0.0 && u != v && grafo_adicionar_aresta(g, v, u, custo, (int)cap)) inseridas++;
    }
    fclose(f);
    printf("Rede %s carregada: %d vertices, %d arestas dirigidas", arquivo, g->n, g->num_arestas);
    if (ignoradas > 0) printf(" (%d linhas ignoradas)", ignoradas);
    printf(".\n");
    return inseridas;
}

Grafo* grafo_transposto(const Grafo* g) {
    Grafo* t = grafo_criar();
    if (t == NULL) return NULL;
    for (int i = 0; i < g->n; i++) grafo_adicionar_vertice(t, g->ids[i]);
    for (int u = 0; u < g->n; u++)
        for (Aresta* e = g->adj[u]; e != NULL; e = e->prox)
            grafo_adicionar_aresta(t, e->destino, u, e->custo, e->capacidade);
    return t;
}

const char* grafo_rotulo(const Grafo* g, TabelaHash* th, int v) {
    if (th != NULL) {
        Destino* d = buscar_por_id(th, (char*)g->ids[v]);
        if (d != NULL) return d->nome;
    }
    return g->ids[v];
}
