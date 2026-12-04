#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "redes.h"

/* ======================= 5.1 Dijkstra ======================= */

typedef struct { double d; int v; } ItemHeap;

static void heap_push(ItemHeap* h, int* tam, double d, int v) {
    int i = (*tam)++;
    while (i > 0) {                       // sobe enquanto for menor que o pai
        int pai = (i - 1) / 2;
        if (h[pai].d <= d) break;
        h[i] = h[pai];
        i = pai;
    }
    h[i].d = d; h[i].v = v;
}

static ItemHeap heap_pop(ItemHeap* h, int* tam) {
    ItemHeap topo = h[0];
    ItemHeap ultimo = h[--(*tam)];
    int i = 0;
    while (1) {                           // desce com o ultimo elemento
        int f = 2 * i + 1;
        if (f >= *tam) break;
        if (f + 1 < *tam && h[f + 1].d < h[f].d) f++;
        if (ultimo.d <= h[f].d) break;
        h[i] = h[f];
        i = f;
    }
    if (*tam > 0) h[i] = ultimo;
    return topo;
}

int dijkstra(const Grafo* g, int origem, double dist[], int pred[]) {
    if (g == NULL || origem < 0 || origem >= g->n) return -1;
    int n = g->n;
    for (int i = 0; i < n; i++) { dist[i] = INF; pred[i] = -1; }

    int* fechado = (int*) calloc(n, sizeof(int));
    ItemHeap* heap = (ItemHeap*) malloc((g->num_arestas + 2) * sizeof(ItemHeap));
    if (fechado == NULL || heap == NULL) { free(fechado); free(heap); return -1; }
    int tam = 0;

    dist[origem] = 0;
    heap_push(heap, &tam, 0, origem);
    while (tam > 0) {
        ItemHeap it = heap_pop(heap, &tam);
        int u = it.v;
        if (fechado[u]) continue;         // entrada antiga (remocao preguicosa)
        fechado[u] = 1;
        for (Aresta* e = g->adj[u]; e != NULL; e = e->prox) {
            if (e->custo < 0) { free(fechado); free(heap); return -1; }  // Dijkstra exige custo >= 0
            if (dist[u] + e->custo < dist[e->destino]) {
                dist[e->destino] = dist[u] + e->custo;
                pred[e->destino] = u;
                heap_push(heap, &tam, dist[e->destino], e->destino);
            }
        }
    }
    free(fechado);
    free(heap);
    return 0;
}

int menor_caminho(const Grafo* g, int origem, int destino,
                  int caminho[], int* tam, double acumulado[]) {
    if (g == NULL || destino < 0 || destino >= g->n) return -1;
    double dist[MAX_V]; int pred[MAX_V];
    if (dijkstra(g, origem, dist, pred) != 0) return -1;
    *tam = 0;
    if (dist[destino] >= INF) return 0;           // nao existe percurso

    int tmp[MAX_V], k = 0;
    for (int v = destino; v != -1; v = pred[v]) tmp[k++] = v;
    for (int i = 0; i < k; i++) {                 // inverte: origem -> destino
        caminho[i] = tmp[k - 1 - i];
        acumulado[i] = dist[caminho[i]];
    }
    *tam = k;
    return 1;
}

/* ======================= 5.2 Ordenacao topologica ======================= */

int ordenacao_topologica(const Grafo* g, int ordem[]) {
    int n = g->n, grau_entrada[MAX_V] = {0}, fila[MAX_V], ini = 0, fim = 0, qtd = 0;
    for (int u = 0; u < n; u++)
        for (Aresta* e = g->adj[u]; e != NULL; e = e->prox) grau_entrada[e->destino]++;
    for (int v = 0; v < n; v++)
        if (grau_entrada[v] == 0) fila[fim++] = v;
    while (ini < fim) {
        int u = fila[ini++];
        ordem[qtd++] = u;
        for (Aresta* e = g->adj[u]; e != NULL; e = e->prox)
            if (--grau_entrada[e->destino] == 0) fila[fim++] = e->destino;
    }
    return qtd;
}

static int dfs_ciclo(const Grafo* g, int u, int cor[], int pilha[], int* topo,
                     int ciclo[], int* tam) {
    cor[u] = 1;                                   // cinza: na pilha de recursao
    pilha[(*topo)++] = u;
    for (Aresta* e = g->adj[u]; e != NULL; e = e->prox) {
        int v = e->destino;
        if (cor[v] == 1) {                        // aresta de retorno = ciclo
            int ini = 0;
            while (pilha[ini] != v) ini++;
            *tam = 0;
            for (int i = ini; i < *topo; i++) ciclo[(*tam)++] = pilha[i];
            return 1;
        }
        if (cor[v] == 0 && dfs_ciclo(g, v, cor, pilha, topo, ciclo, tam)) return 1;
    }
    cor[u] = 2;                                   // preto: concluido
    (*topo)--;
    return 0;
}

int encontrar_ciclo(const Grafo* g, int ciclo[], int* tam) {
    int cor[MAX_V] = {0}, pilha[MAX_V], topo = 0;
    *tam = 0;
    for (int v = 0; v < g->n; v++)
        if (cor[v] == 0 && dfs_ciclo(g, v, cor, pilha, &topo, ciclo, tam)) return 1;
    return 0;
}

/* ======================= 5.3 Kruskal ======================= */

static int achar(int pai[], int x) {              // com compressao de caminho
    while (pai[x] != x) { pai[x] = pai[pai[x]]; x = pai[x]; }
    return x;
}

static int comparar_arestas(const void* a, const void* b) {
    const ArestaMST* x = (const ArestaMST*)a; const ArestaMST* y = (const ArestaMST*)b;
    if (x->custo < y->custo) return -1;
    if (x->custo > y->custo) return 1;
    if (x->u != y->u) return x->u - y->u;          // desempate deterministico
    return x->v - y->v;
}

int arvore_geradora_minima(const Grafo* g, ArestaMST sel[], int* qtd,
                           double* custo_total, int* componentes) {
    if (g == NULL || g->n == 0) return -1;
    ArestaMST* todas = (ArestaMST*) malloc((g->num_arestas + 1) * sizeof(ArestaMST));
    if (todas == NULL) return -1;
    int m = 0;
    for (int u = 0; u < g->n; u++)                 // trata cada aresta como ligacao nao dirigida
        for (Aresta* e = g->adj[u]; e != NULL; e = e->prox)
            if (e->destino != u) { todas[m].u = u; todas[m].v = e->destino; todas[m].custo = e->custo; m++; }
    qsort(todas, m, sizeof(ArestaMST), comparar_arestas);

    int pai[MAX_V];
    for (int i = 0; i < g->n; i++) pai[i] = i;
    *qtd = 0; *custo_total = 0;
    for (int i = 0; i < m && *qtd < g->n - 1; i++) {
        int a = achar(pai, todas[i].u), b = achar(pai, todas[i].v);
        if (a != b) {                              // une dois conjuntos sem formar ciclo
            pai[a] = b;
            sel[(*qtd)++] = todas[i];
            *custo_total += todas[i].custo;
        }
    }
    *componentes = g->n - *qtd;
    free(todas);
    return 0;
}

/* ======================= 5.4 Fluxo maximo (Edmonds-Karp) ======================= */

int fluxo_maximo(const Grafo* g, int s, int t,
                 ArestaFluxo fluxos[], int* qtd_fluxos,
                 ArestaFluxo corte[], int* qtd_corte) {
    if (g == NULL || s < 0 || t < 0 || s >= g->n || t >= g->n || s == t) return -1;
    int n = g->n;
    static int cap0[MAX_V][MAX_V], res[MAX_V][MAX_V];
    memset(cap0, 0, sizeof cap0);
    for (int u = 0; u < n; u++)
        for (Aresta* e = g->adj[u]; e != NULL; e = e->prox)
            if (e->destino != u) cap0[u][e->destino] += e->capacidade;
    memcpy(res, cap0, sizeof res);

    int total = 0;
    while (1) {
        int pred[MAX_V], fila[MAX_V], ini = 0, fim = 0;
        for (int i = 0; i < n; i++) pred[i] = -1;
        pred[s] = s; fila[fim++] = s;
        while (ini < fim && pred[t] == -1) {       // BFS = caminho com menos arestas
            int u = fila[ini++];
            for (int v = 0; v < n; v++)
                if (pred[v] == -1 && res[u][v] > 0) { pred[v] = u; fila[fim++] = v; }
        }
        if (pred[t] == -1) break;                  // nao ha mais caminho aumentante
        int gargalo = 1 << 30;
        for (int v = t; v != s; v = pred[v])
            if (res[pred[v]][v] < gargalo) gargalo = res[pred[v]][v];
        for (int v = t; v != s; v = pred[v]) { res[pred[v]][v] -= gargalo; res[v][pred[v]] += gargalo; }
        total += gargalo;
    }

    *qtd_fluxos = 0; *qtd_corte = 0;
    int alcancavel[MAX_V] = {0}, fila[MAX_V], ini = 0, fim = 0;   // lado S do corte minimo
    alcancavel[s] = 1; fila[fim++] = s;
    while (ini < fim) {
        int u = fila[ini++];
        for (int v = 0; v < n; v++)
            if (!alcancavel[v] && res[u][v] > 0) { alcancavel[v] = 1; fila[fim++] = v; }
    }
    for (int u = 0; u < n; u++)
        for (int v = 0; v < n; v++) {
            int liquido = cap0[u][v] - res[u][v];
            if (liquido > 0) {
                fluxos[*qtd_fluxos].u = u; fluxos[*qtd_fluxos].v = v;
                fluxos[*qtd_fluxos].fluxo = liquido; fluxos[*qtd_fluxos].capacidade = cap0[u][v];
                (*qtd_fluxos)++;
            }
            if (alcancavel[u] && !alcancavel[v] && cap0[u][v] > 0) {
                corte[*qtd_corte].u = u; corte[*qtd_corte].v = v;
                corte[*qtd_corte].fluxo = cap0[u][v]; corte[*qtd_corte].capacidade = cap0[u][v];
                (*qtd_corte)++;
            }
        }
    return total;
}

/* ======================= 5.5 Analise da rede ======================= */

static void dfs_componente(char viz[MAX_V][MAX_V], int n, int u, int visitado[]) {
    visitado[u] = 1;
    for (int v = 0; v < n; v++)
        if (viz[u][v] && !visitado[v]) dfs_componente(viz, n, v, visitado);
}

void analisar_rede(const Grafo* g, AnaliseRede* r) {
    memset(r, 0, sizeof *r);
    int n = g->n;
    r->vertices = n;
    r->arestas_dirigidas = g->num_arestas;
    if (n == 0) return;

    static char viz[MAX_V][MAX_V];                 // vizinhanca sem sentido
    memset(viz, 0, sizeof viz);
    for (int u = 0; u < n; u++)
        for (Aresta* e = g->adj[u]; e != NULL; e = e->prox)
            if (e->destino != u) { viz[u][e->destino] = 1; viz[e->destino][u] = 1; }

    int grau_hub = -1;
    for (int u = 0; u < n; u++) {
        int grau = 0;
        for (int v = 0; v < n; v++) if (viz[u][v]) grau++;
        if (grau == 0) r->isolados++;
        if (grau > grau_hub) { grau_hub = grau; r->vertice_hub = u; }
        for (int v = u + 1; v < n; v++) if (viz[u][v]) r->ligacoes++;
    }
    r->grau_hub = grau_hub;

    int visitado[MAX_V] = {0};
    for (int u = 0; u < n; u++)
        if (!visitado[u]) { r->componentes++; dfs_componente(viz, n, u, visitado); }

    r->densidade = (n > 1) ? (double)g->num_arestas / ((double)n * (n - 1)) : 0.0;
    r->ciclos_independentes = r->ligacoes - n + r->componentes;
    r->tem_ciclo_dirigido = encontrar_ciclo(g, r->ciclo, &r->tam_ciclo);
}
