#include "hash.h"

// Funcao Hash de string (djb2)
static unsigned long hash_string(const unsigned char* str) {
    unsigned long hash = 5381;
    int c;
    while ((c = *str++))
        hash = ((hash << 5) + hash) + c;
    return hash;
}

TabelaHash* criar_tabela(int capacidade) {
    if (capacidade < 1) capacidade = 1;
    TabelaHash* th = (TabelaHash*) malloc(sizeof(TabelaHash));
    if (th == NULL) return NULL;
    th->capacidade = capacidade;
    th->tamanho = 0;
    th->colisoes = 0;
    th->rehashes = 0;
    th->realocacoes = 0;
    th->vetor = (No**) calloc(capacidade, sizeof(No*));
    if (th->vetor == NULL) { free(th); return NULL; }
    return th;
}

// Coloca um no ja alocado no balde certo (insere no inicio da lista).
static void encadear_no(TabelaHash* th, No* novo) {
    int indice = hash_string((const unsigned char*)novo->dado.id) % th->capacidade;
    if (th->vetor[indice] != NULL) th->colisoes++;   // instrumentacao
    novo->proximo = th->vetor[indice];
    th->vetor[indice] = novo;
}

// [T2] Dobra a capacidade e religa TODOS os nos (sem realocar memoria dos nos,
// entao os ponteiros Destino* ja entregues continuam validos).
static void redimensionar(TabelaHash* th) {
    int nova_cap = th->capacidade * 2;
    No** novo_vetor = (No**) calloc(nova_cap, sizeof(No*));
    if (novo_vetor == NULL) return;          // sem memoria: segue com a tabela atual

    No** antigo = th->vetor;
    int cap_antiga = th->capacidade;
    th->vetor = novo_vetor;
    th->capacidade = nova_cap;

    for (int i = 0; i < cap_antiga; i++) {
        No* atual = antigo[i];
        while (atual != NULL) {
            No* prox = atual->proximo;
            encadear_no(th, atual);
            th->realocacoes++;               // custo real O(n) do re-hashing
            atual = prox;
        }
    }
    free(antigo);
    th->rehashes++;
}

int inserir(TabelaHash* th, Destino d) {
    Destino* existente = buscar_por_id(th, d.id);
    if (existente != NULL) {                 // id repetido: atualiza, nao duplica
        *existente = d;
        return 0;
    }
    if ((double)(th->tamanho + 1) / th->capacidade > FATOR_CARGA_MAXIMO)
        redimensionar(th);

    No* novo = (No*) malloc(sizeof(No));
    if (novo == NULL) return 0;
    novo->dado = d;
    encadear_no(th, novo);
    th->tamanho++;
    return 1;
}

// Imprime as metricas instrumentadas
void exibir_metricas(TabelaHash* th) {
    double fator_carga = (double)th->tamanho / th->capacidade;
    printf("--- Metricas da Tabela Hash ---\n");
    printf("Elementos: %d | Capacidade: %d\n", th->tamanho, th->capacidade);
    printf("Total de Colisoes: %d\n", th->colisoes);
    printf("Fator de Carga Atual: %.2f (limite %.2f)\n", fator_carga, FATOR_CARGA_MAXIMO);
    printf("Re-hashings: %d | Nos religados: %ld\n", th->rehashes, th->realocacoes);
}

Destino* buscar_por_id(TabelaHash* th, char* id) {
    int indice = hash_string((const unsigned char*)id) % th->capacidade;
    No* atual = th->vetor[indice];
    while (atual != NULL) {
        if (strcmp(atual->dado.id, id) == 0) {
            return &(atual->dado);
        }
        atual = atual->proximo;
    }
    return NULL;
}

void liberar_tabela(TabelaHash* th) {
    if (th == NULL) return;
    for (int i = 0; i < th->capacidade; i++) {
        No* atual = th->vetor[i];
        while (atual != NULL) {
            No* temp = atual;
            atual = atual->proximo;
            free(temp);
        }
    }
    free(th->vetor);
    free(th);
}
