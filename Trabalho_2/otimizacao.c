#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "otimizacao.h"
#include "redes.h"

#define LIMITE_ESTADOS 80000000UL   // g * (Wc+1) * (We+1): limite de memoria da tabela de decisoes

typedef struct { int qtd; int itens[MAX_ITENS]; } Grupo;

// Organiza os itens em grupos de escolha: cada item com grupo==0 e um grupo sozinho;
// itens com o mesmo grupo>0 formam um grupo (no maximo 1 escolhido).
static int montar_grupos(const ItemMissao* itens, int n, Grupo grupos[]) {
    int chave[MAX_ITENS], ng = 0;
    for (int i = 0; i < n; i++) {
        int k = (itens[i].grupo > 0) ? itens[i].grupo : -(i + 1);
        int g = -1;
        for (int j = 0; j < ng; j++) if (chave[j] == k) { g = j; break; }
        if (g < 0) { g = ng++; chave[g] = k; grupos[g].qtd = 0; }
        grupos[g].itens[grupos[g].qtd++] = i;
    }
    return ng;
}

static int entrada_valida(const ItemMissao* itens, int n, int cap_comb, int cap_equip) {
    if (itens == NULL || n < 0 || n > MAX_ITENS || cap_comb < 0 || cap_equip < 0) return 0;
    for (int i = 0; i < n; i++)
        if (itens[i].combustivel < 0 || itens[i].equipamento < 0 ||
            itens[i].beneficio < 0 || itens[i].grupo < 0) return 0;
    return 1;
}

SolucaoMissao otimizar_missao_dp(const ItemMissao* itens, int n, int cap_comb, int cap_equip) {
    SolucaoMissao sol;
    memset(&sol, 0, sizeof sol);
    if (!entrada_valida(itens, n, cap_comb, cap_equip)) { sol.status = -1; return sol; }
    if (n == 0) return sol;

    Grupo grupos[MAX_ITENS];
    int ng = montar_grupos(itens, n, grupos);
    size_t W1 = (size_t)cap_comb + 1, W2 = (size_t)cap_equip + 1, celulas = W1 * W2;
    if ((unsigned long)ng * celulas > LIMITE_ESTADOS) { sol.status = -2; return sol; }

    // anterior[c][e] = melhor beneficio usando os grupos ja processados com no maximo
    //                  c de combustivel e e de equipamento.
    double* anterior = (double*) calloc(celulas, sizeof(double));
    double* atual    = (double*) malloc(celulas * sizeof(double));
    unsigned char* escolha = (unsigned char*) calloc((size_t)ng * celulas, 1);
    if (anterior == NULL || atual == NULL || escolha == NULL) {
        free(anterior); free(atual); free(escolha);
        sol.status = -2;
        return sol;
    }

    for (int g = 0; g < ng; g++) {
        for (size_t c = 0; c < W1; c++)
            for (size_t e = 0; e < W2; e++) {
                size_t pos = c * W2 + e;
                double melhor = anterior[pos];          // opcao: nao escolher nada deste grupo
                int pick = 0;
                for (int k = 0; k < grupos[g].qtd; k++) {   // opcao: escolher o item k
                    const ItemMissao* it = &itens[grupos[g].itens[k]];
                    if ((size_t)it->combustivel <= c && (size_t)it->equipamento <= e) {
                        double v = anterior[(c - it->combustivel) * W2 + (e - it->equipamento)]
                                   + it->beneficio;
                        if (v > melhor) { melhor = v; pick = k + 1; }
                    }
                }
                atual[pos] = melhor;
                escolha[(size_t)g * celulas + pos] = (unsigned char)pick;
            }
        double* tmp = anterior; anterior = atual; atual = tmp;
    }
    sol.valor = anterior[(W1 - 1) * W2 + (W2 - 1)];

    // Reconstrucao: volta do ultimo grupo ao primeiro seguindo as decisoes gravadas.
    size_t c = W1 - 1, e = W2 - 1;
    for (int g = ng - 1; g >= 0; g--) {
        int pick = escolha[(size_t)g * celulas + c * W2 + e];
        if (pick > 0) {
            int idx = grupos[g].itens[pick - 1];
            sol.escolhidos[sol.qtd++] = idx;
            sol.combustivel_usado += itens[idx].combustivel;
            sol.equipamento_usado += itens[idx].equipamento;
            c -= itens[idx].combustivel;
            e -= itens[idx].equipamento;
        }
    }
    free(anterior); free(atual); free(escolha);
    return sol;
}

/* -------- guloso comparativo -------- */

typedef struct { int idx; double razao; } Candidato;

static int comparar_candidatos(const void* a, const void* b) {
    const Candidato* x = (const Candidato*)a; const Candidato* y = (const Candidato*)b;
    if (x->razao < y->razao) return 1;
    if (x->razao > y->razao) return -1;
    return x->idx - y->idx;
}

SolucaoMissao otimizar_missao_guloso(const ItemMissao* itens, int n, int cap_comb, int cap_equip) {
    SolucaoMissao sol;
    memset(&sol, 0, sizeof sol);
    if (!entrada_valida(itens, n, cap_comb, cap_equip)) { sol.status = -1; return sol; }

    Candidato cand[MAX_ITENS];
    for (int i = 0; i < n; i++) {
        double custo = (cap_comb > 0 ? (double)itens[i].combustivel / cap_comb : 0.0)
                     + (cap_equip > 0 ? (double)itens[i].equipamento / cap_equip : 0.0);
        cand[i].idx = i;
        cand[i].razao = (custo > 0) ? itens[i].beneficio / custo : itens[i].beneficio * 1e12;
    }
    qsort(cand, n, sizeof(Candidato), comparar_candidatos);

    int usados[1024] = {0};           // grupos > 0 ja usados (limite generoso)
    for (int i = 0; i < n; i++) {
        const ItemMissao* it = &itens[cand[i].idx];
        if (sol.combustivel_usado + it->combustivel > cap_comb) continue;
        if (sol.equipamento_usado + it->equipamento > cap_equip) continue;
        if (it->grupo > 0 && it->grupo < 1024 && usados[it->grupo]) continue;
        if (it->grupo > 0 && it->grupo < 1024) usados[it->grupo] = 1;
        sol.escolhidos[sol.qtd++] = cand[i].idx;
        sol.combustivel_usado += it->combustivel;
        sol.equipamento_usado += it->equipamento;
        sol.valor += it->beneficio;
    }
    return sol;
}

/* -------- forca bruta (validacao) -------- */

static void bruta_rec(const ItemMissao* itens, Grupo* grupos, int ng, int g,
                      int cap_comb, int cap_equip, int comb, int equip, double valor,
                      int atuais[], int qtd, SolucaoMissao* melhor) {
    if (comb > cap_comb || equip > cap_equip) return;
    if (g == ng) {
        if (valor > melhor->valor) {
            melhor->valor = valor; melhor->qtd = qtd;
            melhor->combustivel_usado = comb; melhor->equipamento_usado = equip;
            memcpy(melhor->escolhidos, atuais, qtd * sizeof(int));
        }
        return;
    }
    bruta_rec(itens, grupos, ng, g + 1, cap_comb, cap_equip, comb, equip, valor, atuais, qtd, melhor);
    for (int k = 0; k < grupos[g].qtd; k++) {
        int idx = grupos[g].itens[k];
        atuais[qtd] = idx;
        bruta_rec(itens, grupos, ng, g + 1, cap_comb, cap_equip,
                  comb + itens[idx].combustivel, equip + itens[idx].equipamento,
                  valor + itens[idx].beneficio, atuais, qtd + 1, melhor);
    }
}

SolucaoMissao otimizar_missao_forca_bruta(const ItemMissao* itens, int n, int cap_comb, int cap_equip) {
    SolucaoMissao sol;
    memset(&sol, 0, sizeof sol);
    if (!entrada_valida(itens, n, cap_comb, cap_equip) || n > 20) { sol.status = -1; return sol; }
    Grupo grupos[MAX_ITENS];
    int ng = montar_grupos(itens, n, grupos), atuais[MAX_ITENS];
    bruta_rec(itens, grupos, ng, 0, cap_comb, cap_equip, 0, 0, 0.0, atuais, 0, &sol);
    return sol;
}

/* ===================== integracao com o sistema ===================== */

static int comparar_itens_nome(const void* a, const void* b) {
    return strcmp(((const ItemMissao*)a)->nome, ((const ItemMissao*)b)->nome);
}

int montar_itens_missao(TabelaHash* th, const Grafo* rede, const char* base_id,
                        ItemMissao itens[], int max, int imprimir_excluidos) {
    int base = grafo_indice(rede, base_id);
    if (base < 0) { printf("Erro: base '%s' nao existe na rede.\n", base_id); return -1; }
    double dist[MAX_V]; int pred[MAX_V];
    if (dijkstra(rede, base, dist, pred) != 0) { printf("Erro: rede invalida.\n"); return -1; }

    int qtd = 0;
    for (int i = 0; i < th->capacidade; i++)
        for (No* p = th->vetor[i]; p != NULL; p = p->proximo) {
            const Destino* d = &p->dado;
            if (strcmp(d->id, base_id) == 0) continue;            // a base nao e destino
            int v = grafo_indice(rede, d->id);
            if (v < 0 || dist[v] >= INF) {
                if (imprimir_excluidos) printf("  (fora da missao: %s nao e alcancavel desde a base)\n", d->nome);
                continue;
            }
            if (qtd >= max) break;
            ItemMissao* it = &itens[qtd++];
            strncpy(it->id, d->id, sizeof it->id - 1);   it->id[sizeof it->id - 1] = '\0';
            strncpy(it->nome, d->nome, sizeof it->nome - 1); it->nome[sizeof it->nome - 1] = '\0';
            double un = dist[v] / UNIDADE_COMBUSTIVEL;
            it->combustivel = (int)un;
            if (un > it->combustivel) it->combustivel++;           // arredonda para cima
            it->equipamento = d->equipamento;
            it->beneficio = d->beneficio;
            it->grupo = d->grupo;
        }
    qsort(itens, qtd, sizeof(ItemMissao), comparar_itens_nome);
    return qtd;
}

static void imprimir_solucao(const char* titulo, const SolucaoMissao* s, const ItemMissao* itens,
                             int cap_comb, int cap_equip) {
    printf("\n[%s]\n", titulo);
    if (s->status == -1) { printf("  Entrada invalida.\n"); return; }
    if (s->status == -2) { printf("  Instancia grande demais para a tabela da DP (reduza as capacidades).\n"); return; }
    if (s->qtd == 0) printf("  Nenhum destino cabe nos recursos informados.\n");
    for (int i = 0; i < s->qtd; i++) {
        const ItemMissao* it = &itens[s->escolhidos[i]];
        printf("  -> %-14s combustivel %5d | equipamento %3d t | beneficio %9.1f\n",
               it->nome, it->combustivel, it->equipamento, it->beneficio);
    }
    printf("  Combustivel usado: %d/%d | Equipamento usado: %d/%d t | Beneficio total: %.1f\n",
           s->combustivel_usado, cap_comb, s->equipamento_usado, cap_equip, s->valor);
}

void executar_otimizacao_dp(TabelaHash* th, const Grafo* rede, const char* base_id,
                            int cap_comb, int cap_equip) {
    ItemMissao itens[MAX_ITENS];
    printf("\n--- Otimizacao de Missao (Programacao Dinamica) ---\n");
    int n = montar_itens_missao(th, rede, base_id, itens, MAX_ITENS, 1);
    if (n < 0) return;
    if (cap_comb < 0 || cap_equip < 0) { printf("Capacidades nao podem ser negativas.\n"); return; }

    printf("Base: %s | Candidatos: %d | Capacidades: %d un. de combustivel, %d t de equipamento\n",
           base_id, n, cap_comb, cap_equip);
    printf("%-14s %11s %12s %10s %6s\n", "Destino", "Combustivel", "Equipamento", "Beneficio", "Grupo");
    for (int i = 0; i < n; i++)
        printf("%-14s %11d %12d %10.1f %6d\n", itens[i].nome, itens[i].combustivel,
               itens[i].equipamento, itens[i].beneficio, itens[i].grupo);

    SolucaoMissao dp = otimizar_missao_dp(itens, n, cap_comb, cap_equip);
    SolucaoMissao gl = otimizar_missao_guloso(itens, n, cap_comb, cap_equip);
    imprimir_solucao("Solucao OTIMA (Programacao Dinamica)", &dp, itens, cap_comb, cap_equip);
    imprimir_solucao("Comparativo: estrategia gulosa (razao beneficio/custo)", &gl, itens, cap_comb, cap_equip);
    if (dp.status == 0 && gl.status == 0) {
        if (dp.valor > gl.valor)
            printf("\n=> A DP superou o guloso em %.1f de beneficio (%.1f%% a mais).\n",
                   dp.valor - gl.valor, gl.valor > 0 ? 100.0 * (dp.valor - gl.valor) / gl.valor : 100.0);
        else
            printf("\n=> Neste cenario o guloso empatou com a DP.\n");
    }
}

void executar_cenarios_dp(TabelaHash* th, const Grafo* rede, const char* base_id) {
    static const int cenarios[][2] = { {40, 30}, {80, 60}, {150, 100}, {300, 150}, {600, 250}, {1100, 400} };
    ItemMissao itens[MAX_ITENS];
    int n = montar_itens_missao(th, rede, base_id, itens, MAX_ITENS, 0);
    if (n < 0) return;
    printf("\n--- Cenarios de missao: DP x Guloso (%d candidatos) ---\n", n);
    printf("%-22s %12s %12s %10s\n", "Cenario (comb, equip)", "DP", "Guloso", "Diferenca");
    for (size_t i = 0; i < sizeof cenarios / sizeof cenarios[0]; i++) {
        SolucaoMissao dp = otimizar_missao_dp(itens, n, cenarios[i][0], cenarios[i][1]);
        SolucaoMissao gl = otimizar_missao_guloso(itens, n, cenarios[i][0], cenarios[i][1]);
        char rotulo[32];
        snprintf(rotulo, sizeof rotulo, "(%d, %d t)", cenarios[i][0], cenarios[i][1]);
        double dif = dp.valor - gl.valor;
        if (dif < 1e-9 && dif > -1e-9) dif = 0;              // evita imprimir -0.0
        printf("%-22s %12.1f %12.1f %10.1f\n", rotulo, dp.valor, gl.valor, dif);
    }
}
