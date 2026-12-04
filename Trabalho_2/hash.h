#ifndef HASH_H
#define HASH_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Elemento do universo (Sistema Solar).  [T2] campos novos marcados.
typedef struct {
    char id[50];
    char nome[50];
    double custo;      // semieixo maior da orbita (km)  -> custo logistico (T1)
    double beneficio;  // raio medio (km)                -> area de exploracao (T1)
    char tipo[20];     // [T2] base, planeta, gasoso, lua, anao
    int equipamento;   // [T2] toneladas de equipamento exigidas pela missao
    int grupo;         // [T2] 0 = livre; mesmo numero > 0 = exclusao mutua
} Destino;

// No da Tabela Hash (Encadeamento Separado)
typedef struct No {
    Destino dado;
    struct No* proximo;
} No;

// Estrutura da Tabela Hash
typedef struct {
    No** vetor;
    int capacidade;
    int tamanho;
    int colisoes;      // insercoes em balde ja ocupado (inclui as do re-hashing)
    int rehashes;      // [T2] quantas vezes a tabela foi redimensionada
    long realocacoes;  // [T2] nos religados durante os re-hashings
} TabelaHash;

// Re-hashing automatico quando tamanho/capacidade passar deste valor.
#define FATOR_CARGA_MAXIMO 0.75

TabelaHash* criar_tabela(int capacidade);
// Devolve 1 se inseriu um elemento novo, 0 se o id ja existia (e foi atualizado).
int inserir(TabelaHash* th, Destino d);
Destino* buscar_por_id(TabelaHash* th, char* id);
void exibir_metricas(TabelaHash* th);
void liberar_tabela(TabelaHash* th);

#endif
