#ifndef REDES_H
#define REDES_H
#include "grafo.h"

#define INF 1e18

// ---- 5.1 Planejamento de deslocamentos (Dijkstra com heap binaria) ----
// dist[v] = custo minimo origem->v (INF se inalcancavel); pred[v] = antecessor.
int dijkstra(const Grafo* g, int origem, double dist[], int pred[]);        // 0 ok, -1 invalido
// 1 = caminho encontrado, 0 = nao existe caminho, -1 = entrada invalida.
// acumulado[i] = custo da origem ate caminho[i].
int menor_caminho(const Grafo* g, int origem, int destino,
                  int caminho[], int* tam, double acumulado[]);

// ---- 5.2 Organizacao de atividades (ordenacao topologica - Kahn) ----
// Devolve quantos vertices foram ordenados. Se < g->n, ha ciclo de dependencias.
int ordenacao_topologica(const Grafo* g, int ordem[]);
// Acha um ciclo dirigido (DFS). Devolve 1 e preenche ciclo[0..tam-1] se existir.
int encontrar_ciclo(const Grafo* g, int ciclo[], int* tam);

// ---- 5.3 Planejamento de conexoes (arvore geradora minima - Kruskal) ----
typedef struct { int u, v; double custo; } ArestaMST;
// sel deve ter espaco para MAX_V posicoes. Se o grafo for desconexo, devolve a
// floresta geradora minima (componentes > 1). 0 ok, -1 invalido.
int arvore_geradora_minima(const Grafo* g, ArestaMST sel[], int* qtd,
                           double* custo_total, int* componentes);

// ---- 5.4 Transferencia de recursos (fluxo maximo - Edmonds-Karp) ----
typedef struct { int u, v, fluxo, capacidade; } ArestaFluxo;
// fluxos: arestas com fluxo liquido > 0; corte: arestas do corte minimo (gargalos).
// Devolve o fluxo maximo, ou -1 se a entrada for invalida (origem == destino, indices).
int fluxo_maximo(const Grafo* g, int origem, int destino,
                 ArestaFluxo fluxos[], int* qtd_fluxos,
                 ArestaFluxo corte[], int* qtd_corte);

// ---- 5.5 Analise das relacoes ----
typedef struct {
    int vertices, arestas_dirigidas, ligacoes;   // ligacoes = pares nao ordenados distintos
    double densidade;                            // arestas / (n*(n-1))
    int componentes;                             // componentes (ignorando o sentido)
    int ciclos_independentes;                    // ligacoes - vertices + componentes
    int isolados;
    int tem_ciclo_dirigido;
    int ciclo[MAX_V]; int tam_ciclo;
    int vertice_hub, grau_hub;                   // vertice com mais ligacoes
} AnaliseRede;
void analisar_rede(const Grafo* g, AnaliseRede* r);

#endif
