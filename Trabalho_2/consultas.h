#ifndef CONSULTAS_H
#define CONSULTAS_H
#include "hash.h"
#include "trie.h"
#include "arvore_b.h"

//Pesquisa (por atributo relevante: Nome) - T1, busca sequencial O(n)
Destino* pesquisar_por_nome(TabelaHash* th, char* nome);

//Listagem e filtragem (ex: beneficio >= X) - T1
void listar_filtrados(TabelaHash* th, double min_beneficio);

//Operações adicionais (Relatório de Extremos de Custo) - T1
void relatorio_extremos(TabelaHash* th);

// ---- [T2] consultas apoiadas na Trie e na Arvore B ----
// Autocompletar nomes por prefixo (Trie). Mostra os nos visitados.
void autocompletar_nome(Trie* t, const char* prefixo);
// Listagem ordenada por custo e por faixa de custo (Arvore B).
void listar_ordenado_por_custo(ArvoreB* a);
void listar_faixa_custo(ArvoreB* a, double min, double max);
// Extremos de custo em O(log n) pela Arvore B (equivale ao relatorio da T1).
void relatorio_extremos_arvore(ArvoreB* a);

#endif
