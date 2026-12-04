#ifndef ARVORE_B_H
#define ARVORE_B_H
#include "hash.h"

// Arvore B indexada pelo CUSTO do destino (listagem ordenada e consulta por faixa).
// Parametro: grau minimo t >= 2  -> cada no tem de t-1 a 2t-1 chaves (a raiz pode ter menos).
//
// [T2] Mudanca justificada em relacao a interface da Parte 1:
//  - a raiz muda de lugar quando ela se divide, entao a insercao nao pode receber
//    um NoArvoreB* por valor. arvore_b_criar() devolve um "ArvoreB*" (wrapper) que
//    guarda a raiz atual e os contadores de instrumentacao (splits e altura).
typedef struct NoArvoreB NoArvoreB;
typedef struct ArvoreB ArvoreB;

ArvoreB* arvore_b_criar(int grau_minimo);
void arvore_b_inserir(ArvoreB* a, double custo, Destino d);
Destino* arvore_b_buscar(ArvoreB* a, double custo);               // chave exata
Destino* arvore_b_minimo(ArvoreB* a);                              // menor custo
Destino* arvore_b_maximo(ArvoreB* a);                              // maior custo
int arvore_b_listar_ordenado(ArvoreB* a, int imprimir);            // devolve a quantidade
int arvore_b_listar_intervalo(ArvoreB* a, double min, double max, int imprimir);

// Instrumentacao
int  arvore_b_splits(const ArvoreB* a);
int  arvore_b_altura(const ArvoreB* a);        // numero de niveis (1 = so a raiz)
int  arvore_b_total_chaves(const ArvoreB* a);
long arvore_b_nos_visitados_ultima(const ArvoreB* a);
void arvore_b_exibir_metricas(const ArvoreB* a);
void arvore_b_exibir_estrutura(const ArvoreB* a);  // desenha a arvore por niveis

// Verifica os invariantes da Arvore B (usado nos testes). 1 = valida.
int arvore_b_valida(const ArvoreB* a);
void arvore_b_liberar(ArvoreB* a);

#endif
