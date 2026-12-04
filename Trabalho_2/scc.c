#include <stdio.h>
#include <string.h>
#include "scc.h"

// 1a passada: DFS no grafo original empilhando os vertices pelo tempo de termino.
static void dfs_ordem(const Grafo* g, int u, int visitado[], int ordem[], int* qtd) {
    visitado[u] = 1;
    for (Aresta* e = g->adj[u]; e != NULL; e = e->prox)
        if (!visitado[e->destino]) dfs_ordem(g, e->destino, visitado, ordem, qtd);
    ordem[(*qtd)++] = u;
}

// 2a passada: DFS no grafo transposto; tudo que for alcancado forma um grupo.
static void dfs_grupo(const Grafo* gt, int u, int comp[], int id) {
    comp[u] = id;
    for (Aresta* e = gt->adj[u]; e != NULL; e = e->prox)
        if (comp[e->destino] == -1) dfs_grupo(gt, e->destino, comp, id);
}

int kosaraju(const Grafo* g, int comp[]) {
    int n = g->n, visitado[MAX_V] = {0}, ordem[MAX_V], qtd = 0;
    for (int v = 0; v < n; v++) comp[v] = -1;
    for (int v = 0; v < n; v++)
        if (!visitado[v]) dfs_ordem(g, v, visitado, ordem, &qtd);

    Grafo* gt = grafo_transposto(g);
    if (gt == NULL) return 0;
    int k = 0;
    for (int i = n - 1; i >= 0; i--) {             // do ultimo a terminar para o primeiro
        int v = ordem[i];
        if (comp[v] == -1) dfs_grupo(gt, v, comp, k++);
    }
    grafo_liberar(gt);
    return k;
}

void exibir_scc(const Grafo* g, TabelaHash* th, const int comp[], int k) {
    printf("\n--- Grupos fortemente conectados (Kosaraju): %d grupo(s) ---\n", k);
    int tem_saida[MAX_V] = {0}, tem_entrada[MAX_V] = {0};
    for (int u = 0; u < g->n; u++)
        for (Aresta* e = g->adj[u]; e != NULL; e = e->prox)
            if (comp[u] != comp[e->destino]) { tem_saida[comp[u]] = 1; tem_entrada[comp[e->destino]] = 1; }

    for (int c = 0; c < k; c++) {
        int tamanho = 0;
        for (int v = 0; v < g->n; v++) if (comp[v] == c) tamanho++;
        printf("Grupo %d (%d elemento%s): ", c, tamanho, tamanho == 1 ? "" : "s");
        int primeiro = 1;
        for (int v = 0; v < g->n; v++)
            if (comp[v] == c) { printf("%s%s", primeiro ? "" : ", ", grafo_rotulo(g, th, v)); primeiro = 0; }
        if (!tem_entrada[c] && !tem_saida[c]) printf("  [isolado]");
        else if (!tem_entrada[c]) printf("  [grupo de ORIGEM: nada de fora chega aqui]");
        else if (!tem_saida[c])  printf("  [grupo SUMIDOURO: da para chegar, mas nao ha volta]");
        printf("\n");
    }

    int algum = 0;
    for (int a = 0; a < k; a++)
        for (int b = 0; b < k; b++) {
            if (a == b) continue;
            int liga = 0;
            for (int u = 0; u < g->n && !liga; u++)
                if (comp[u] == a)
                    for (Aresta* e = g->adj[u]; e != NULL; e = e->prox)
                        if (comp[e->destino] == b) { liga = 1; break; }
            if (liga) {
                if (!algum) printf("Relacao entre grupos (so ha ida):\n");
                printf("  Grupo %d -> Grupo %d\n", a, b);
                algum = 1;
            }
        }
    if (k == 1) printf("Todos os elementos se alcancam mutuamente: a rede e fortemente conexa.\n");
}
