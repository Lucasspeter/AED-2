#ifndef OTIMIZACAO_H
#define OTIMIZACAO_H
#include "hash.h"
#include "grafo.h"

// ===== Otimizacao de recursos com Programacao Dinamica =====
// Problema: "Mochila 0/1 de DOIS recursos com grupos de exclusao mutua".
//  - recursos: combustivel e equipamento (toneladas), ambos limitados;
//  - cada destino tem um beneficio; escolher e tudo-ou-nada (0/1);
//  - destinos do mesmo grupo (>0) NAO podem ser escolhidos juntos.

#define MAX_ITENS 64
#define UNIDADE_COMBUSTIVEL 10.0   // 1 unidade de combustivel = 10 Mkm equivalentes de rota

typedef struct {
    char id[50];
    char nome[50];
    int combustivel;      // unidades de combustivel (custo da rota ate o destino)
    int equipamento;      // toneladas
    double beneficio;
    int grupo;            // 0 = livre
} ItemMissao;

typedef struct {
    int status;                       // 0 ok | -1 entrada invalida | -2 instancia grande demais
    int qtd;                          // quantos destinos foram escolhidos
    int escolhidos[MAX_ITENS];        // indices em itens[]
    int combustivel_usado, equipamento_usado;
    double valor;                     // beneficio total
} SolucaoMissao;

// Solucao exata por Programacao Dinamica: O(n * Wc * We) tempo, O(g * Wc * We) memoria.
SolucaoMissao otimizar_missao_dp(const ItemMissao* itens, int n, int cap_comb, int cap_equip);
// Estrategia gulosa (razao beneficio/custo normalizado) na MESMA instancia - para comparar.
SolucaoMissao otimizar_missao_guloso(const ItemMissao* itens, int n, int cap_comb, int cap_equip);
// Forca bruta exponencial: so para validar a DP nos testes (n pequeno).
SolucaoMissao otimizar_missao_forca_bruta(const ItemMissao* itens, int n, int cap_comb, int cap_equip);

// ---- Integracao com o sistema (Hash + rede de rotas) ----
// Monta os itens a partir da Hash; o custo de combustivel e o menor caminho (Dijkstra) da
// base ate o destino na rede. Destinos inalcancaveis ficam de fora. Devolve a quantidade.
int montar_itens_missao(TabelaHash* th, const Grafo* rede, const char* base_id,
                        ItemMissao itens[], int max, int imprimir_excluidos);
void executar_otimizacao_dp(TabelaHash* th, const Grafo* rede, const char* base_id,
                            int cap_comb, int cap_equip);
void executar_cenarios_dp(TabelaHash* th, const Grafo* rede, const char* base_id);

#endif
