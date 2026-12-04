#ifndef TRIE_H
#define TRIE_H
#include "hash.h" // Para reutilizar a struct Destino

// Trie sobre os NOMES dos destinos (sem diferenciar maiusculas/minusculas, ASCII).
//
// [T2] Mudanca justificada em relacao a interface da Parte 1:
//  - trie_criar() devolve um "Trie*" (wrapper com a raiz + contadores) em vez de
//    NoTrie*, porque as metricas exigidas (nos visitados) precisam de um dono;
//  - trie_buscar_prefixo() passou a devolver VARIOS resultados (autocompletar),
//    pois um unico Destino* nao representa "todos os nomes com este prefixo".
typedef struct NoTrie NoTrie;
typedef struct Trie Trie;

Trie* trie_criar(void);
// 1 = palavra nova, 0 = palavra ja existia (dado atualizado), -1 = invalida
int trie_inserir(Trie* t, const char* palavra, Destino d);
// Busca exata. Devolve NULL se nao existir.
Destino* trie_buscar(Trie* t, const char* palavra);
// Autocompletar: guarda ate 'max' resultados (ordem alfabetica) e devolve o total encontrado.
int trie_buscar_prefixo(Trie* t, const char* prefixo, Destino* resultados, int max);

// Instrumentacao
long trie_nos_visitados_ultima(const Trie* t);   // da ultima operacao de busca
long trie_nos_visitados_total(const Trie* t);    // acumulado
int  trie_total_nos(const Trie* t);
int  trie_total_palavras(const Trie* t);
void trie_exibir_metricas(const Trie* t);
void trie_liberar(Trie* t);

#endif
