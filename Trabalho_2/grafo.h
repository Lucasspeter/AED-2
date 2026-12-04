#ifndef GRAFO_H
#define GRAFO_H
#include "hash.h"

// Grafo DIRIGIDO e ponderado com lista de adjacencia.
// Um enlace bidirecional e guardado como duas arestas (u->v e v->u).
#define MAX_V 64

typedef struct Aresta {
    int destino;
    double custo;          // custo da ligacao (Mkm equivalentes; ou 1 em grafos de atividades)
    int capacidade;        // capacidade de transporte/comunicacao
    struct Aresta* prox;
} Aresta;

typedef struct {
    int n;                       // vertices
    int num_arestas;             // arestas dirigidas
    char ids[MAX_V][50];         // id de cada vertice (o mesmo id do Destino)
    Aresta* adj[MAX_V];
} Grafo;

Grafo* grafo_criar(void);
void grafo_liberar(Grafo* g);

int grafo_indice(const Grafo* g, const char* id);                 // -1 se nao existe
int grafo_adicionar_vertice(Grafo* g, const char* id);            // devolve o indice (-1 = cheio)
int grafo_adicionar_aresta(Grafo* g, int u, int v, double custo, int capacidade); // 1 ok, 0 invalido

// Cria um vertice para cada Destino da Hash (ordem alfabetica de id).
int grafo_adicionar_destinos(Grafo* g, TabelaHash* th);

// Le arestas de um CSV: origem,destino[,custo[,capacidade[,bidirecional]]]
// Se th != NULL, ignora (com aviso) arestas cujos extremos nao existam na Hash.
// Devolve o numero de arestas dirigidas inseridas, ou -1 se o arquivo nao abriu.
int grafo_carregar_csv(Grafo* g, TabelaHash* th, const char* arquivo);

Grafo* grafo_transposto(const Grafo* g);

// Nome amigavel do vertice (nome do Destino na Hash, ou o proprio id).
const char* grafo_rotulo(const Grafo* g, TabelaHash* th, int v);

#endif
