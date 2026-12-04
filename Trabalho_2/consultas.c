#include <stdio.h>
#include <string.h>
#include "consultas.h"

//Pesquisa (Percorre a tabela buscando pelo atributo 'nome')
Destino* pesquisar_por_nome(TabelaHash* th, char* nome) {
    for (int i = 0; i < th->capacidade; i++) {
        No* atual = th->vetor[i];
        while (atual != NULL) {
            if (strcmp(atual->dado.nome, nome) == 0) {
                return &(atual->dado); // Encontrou
            }
            atual = atual->proximo;
        }
    }
    return NULL;
}

// Listagem e filtragem (Gera listagem baseada em um critério)
void listar_filtrados(TabelaHash* th, double min_beneficio) {
    printf("\n--- Filtragem: Destinos com Beneficio >= %.2f ---\n", min_beneficio);
    int encontrou = 0;
    
    for (int i = 0; i < th->capacidade; i++) {
        No* atual = th->vetor[i];
        while (atual != NULL) {
            if (atual->dado.beneficio >= min_beneficio) {
                printf("- %s (ID: %s | Beneficio: %.2f | Custo: %.2f)\n", 
                       atual->dado.nome, atual->dado.id, atual->dado.beneficio, atual->dado.custo);
                encontrou = 1;
            }
            atual = atual->proximo;
        }
    }
    if (!encontrou) printf("Nenhum destino atende ao criterio.\n");
}

//Operacao Adicional (Justificativa: Missões espaciais precisam saber imediatamente o corpo celeste mais acessível e o mais custoso)

void relatorio_extremos(TabelaHash* th) {
    Destino* mais_barato = NULL;
    Destino* mais_caro = NULL;

    for (int i = 0; i < th->capacidade; i++) {
        No* atual = th->vetor[i];
        while (atual != NULL) {
            if (mais_barato == NULL || atual->dado.custo < mais_barato->custo) {
                mais_barato = &(atual->dado);
            }
            if (mais_caro == NULL || atual->dado.custo > mais_caro->custo) {
                mais_caro = &(atual->dado);
            }
            atual = atual->proximo;
        }
    }

    printf("\n--- Relatorio de Extremos da Galaxia ---\n");
    if (mais_barato) 
        printf("Destino Mais Acessivel: %s (Custo: %.2f)\n", mais_barato->nome, mais_barato->custo);
    if (mais_caro) 
        printf("Destino Mais Custoso: %s (Custo: %.2f)\n", mais_caro->nome, mais_caro->custo);
}
/* ===================== [T2] Trie e Arvore B ===================== */

void autocompletar_nome(Trie* t, const char* prefixo) {
    Destino resultados[32];
    int achados = trie_buscar_prefixo(t, prefixo, resultados, 32);
    printf("\n--- Autocompletar: nomes com prefixo '%s' ---\n", prefixo);
    if (achados == 0) printf("Nenhum nome encontrado.\n");
    for (int i = 0; i < achados && i < 32; i++)
        printf("- %s (ID: %s | Custo: %.2f | Beneficio: %.2f)\n",
               resultados[i].nome, resultados[i].id, resultados[i].custo, resultados[i].beneficio);
    if (achados > 32) printf("(mostrando 32 de %d)\n", achados);
    printf("[Trie] nos visitados nesta busca: %ld\n", trie_nos_visitados_ultima(t));
}

void listar_ordenado_por_custo(ArvoreB* a) {
    printf("\n--- Destinos em ordem crescente de custo (Arvore B) ---\n");
    int n = arvore_b_listar_ordenado(a, 1);
    printf("[Arvore B] %d destinos | nos visitados: %ld\n", n, arvore_b_nos_visitados_ultima(a));
}

void listar_faixa_custo(ArvoreB* a, double min, double max) {
    printf("\n--- Destinos com custo entre %.2f e %.2f (Arvore B) ---\n", min, max);
    int n = arvore_b_listar_intervalo(a, min, max, 1);
    if (n == 0) printf("Nenhum destino nessa faixa.\n");
    printf("[Arvore B] %d destinos | nos visitados: %ld (a poda evita percorrer a arvore toda)\n",
           n, arvore_b_nos_visitados_ultima(a));
}

void relatorio_extremos_arvore(ArvoreB* a) {
    Destino* menor = arvore_b_minimo(a);
    Destino* maior = arvore_b_maximo(a);
    printf("\n--- Extremos de custo via Arvore B (descida pelas pontas, O(log n)) ---\n");
    if (menor) printf("Destino Mais Acessivel: %s (Custo: %.2f)\n", menor->nome, menor->custo);
    if (maior) printf("Destino Mais Custoso: %s (Custo: %.2f)\n", maior->nome, maior->custo);
}
