#ifndef SCC_H
#define SCC_H
#include "grafo.h"

// Funcionalidade adicional - Opcao A: grupos fortemente conectados (Kosaraju).
// comp[v] = numero do grupo de v. Devolve a quantidade de grupos.
// Os grupos saem numerados em ORDEM TOPOLOGICA do grafo condensado: toda aresta entre
// grupos diferentes vai de um numero menor para um maior.
int kosaraju(const Grafo* g, int comp[]);

// Imprime os grupos, como se relacionam e quais sao "fonte" / "sumidouro".
void exibir_scc(const Grafo* g, TabelaHash* th, const int comp[], int k);

#endif
