#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hash.h"
#include "dados.h"
#include "consultas.h"
#include "guloso.h"
#include "trie.h"
#include "arvore_b.h"
#include "grafo.h"
#include "redes.h"
#include "scc.h"
#include "otimizacao.h"
#include "util.h"

#define BASE_ID "terre"        // base de operacoes das missoes (a Terra)
#define GRAU_MINIMO_ARVORE_B 2 // t=2: com poucos dados os splits e a altura ficam visiveis

typedef struct {
    TabelaHash* hash;
    Trie* trie;
    ArvoreB* arvore;
    Grafo* rede;
    Grafo* atividades;
    char dir[200];
} Sistema;

static void caminho_dados(const Sistema* s, const char* arquivo, char* out, size_t tam) {
    snprintf(out, tam, "%s/%s", s->dir, arquivo);
}

/* ---------- carga e indexacao ---------- */

// Constroi a Trie (por nome) e a Arvore B (por custo) a partir da Hash.
static void indexar(Sistema* s) {
    for (int i = 0; i < s->hash->capacidade; i++)
        for (No* p = s->hash->vetor[i]; p != NULL; p = p->proximo) {
            trie_inserir(s->trie, p->dado.nome, p->dado);
            arvore_b_inserir(s->arvore, p->dado.custo, p->dado);
        }
}

static void carregar_rede(Sistema* s, const char* arquivo) {
    Grafo* nova = grafo_criar();
    grafo_adicionar_destinos(nova, s->hash);
    if (grafo_carregar_csv(nova, s->hash, arquivo) < 0) { grafo_liberar(nova); return; }
    grafo_liberar(s->rede);
    s->rede = nova;
}

static void carregar_atividades(Sistema* s, const char* arquivo) {
    Grafo* nova = grafo_criar();
    if (grafo_carregar_csv(nova, NULL, arquivo) < 0) { grafo_liberar(nova); return; }
    grafo_liberar(s->atividades);
    s->atividades = nova;
}

/* ---------- auxiliares de interface ---------- */

// Aceita o id (ex: "mars") ou o nome (ex: "Mars", "mars", "moon") do destino.
static int pedir_vertice(Sistema* s, const char* prompt) {
    char txt[64];
    if (!ler_linha(prompt, txt, sizeof txt) || txt[0] == '\0') { printf("Entrada vazia.\n"); return -1; }
    int v = grafo_indice(s->rede, txt);
    if (v < 0) {
        Destino* d = trie_buscar(s->trie, txt);          // tenta pelo nome (Trie)
        if (d != NULL) v = grafo_indice(s->rede, d->id);
    }
    if (v < 0) printf("Destino '%s' nao encontrado (use o id, ex: terre, mars, pluton).\n", txt);
    return v;
}

static void imprimir_caminho(Sistema* s, const int* caminho, int tam, const double* acum) {
    for (int i = 0; i < tam; i++) {
        printf("  %d. %-14s", i + 1, grafo_rotulo(s->rede, s->hash, caminho[i]));
        if (i == 0) printf(" (partida)\n");
        else printf(" (+%.3f, acumulado %.3f)\n", acum[i] - acum[i - 1], acum[i]);
    }
}

/* ---------- funcionalidades da rede (Secao 5) ---------- */

static void opcao_rota(Sistema* s) {
    int o = pedir_vertice(s, "Origem (id ou nome): ");
    if (o < 0) return;
    int d = pedir_vertice(s, "Destino (id ou nome): ");
    if (d < 0) return;
    int caminho[MAX_V], tam; double acum[MAX_V];
    int r = menor_caminho(s->rede, o, d, caminho, &tam, acum);
    printf("\n--- Menor percurso (Dijkstra) ---\n");
    if (r == 1) {
        imprimir_caminho(s, caminho, tam, acum);
        printf("Custo total: %.3f Mkm equivalentes (%d escala%s)\n", acum[tam - 1], tam - 1, tam == 2 ? "" : "s");
    } else if (r == 0) {
        printf("Nao existe percurso de %s ate %s nesta rede.\n",
               grafo_rotulo(s->rede, s->hash, o), grafo_rotulo(s->rede, s->hash, d));
    } else printf("Entrada invalida.\n");
}

static void opcao_atividades(Sistema* s) {
    Grafo* g = s->atividades;
    printf("\n--- Sequencia de atividades (ordenacao topologica) ---\n");
    if (g == NULL || g->n == 0) { printf("Nenhuma atividade carregada.\n"); return; }
    int ordem[MAX_V];
    int qtd = ordenacao_topologica(g, ordem);
    if (qtd == g->n) {
        printf("Sequencia valida de execucao (%d atividades):\n", qtd);
        for (int i = 0; i < qtd; i++) printf("  %2d. %s\n", i + 1, g->ids[ordem[i]]);
    } else {
        int ciclo[MAX_V], tam;
        printf("IMPOSSIVEL: as dependencias sao incompativeis (%d de %d atividades nao podem ser ordenadas).\n",
               g->n - qtd, g->n);
        if (encontrar_ciclo(g, ciclo, &tam)) {
            printf("Ciclo de dependencias encontrado: ");
            for (int i = 0; i < tam; i++) printf("%s -> ", g->ids[ciclo[i]]);
            printf("%s\n", g->ids[ciclo[0]]);
        }
    }
}

static void opcao_mst(Sistema* s) {
    ArestaMST sel[MAX_V]; int qtd, comp; double total;
    printf("\n--- Conexoes de menor custo (Kruskal) ---\n");
    if (arvore_geradora_minima(s->rede, sel, &qtd, &total, &comp) != 0) { printf("Rede vazia.\n"); return; }
    for (int i = 0; i < qtd; i++)
        printf("  %-14s <-> %-14s custo %.3f\n", grafo_rotulo(s->rede, s->hash, sel[i].u),
               grafo_rotulo(s->rede, s->hash, sel[i].v), sel[i].custo);
    printf("%d ligacoes selecionadas | Custo total de implantacao: %.3f\n", qtd, total);
    if (comp > 1) printf("ATENCAO: a rede e desconexa (%d partes): o resultado e uma floresta, nao uma arvore unica.\n", comp);
}

static void opcao_fluxo(Sistema* s) {
    int o = pedir_vertice(s, "Origem do fluxo (id ou nome): ");
    if (o < 0) return;
    int d = pedir_vertice(s, "Destino do fluxo (id ou nome): ");
    if (d < 0) return;
    ArestaFluxo fl[MAX_V * MAX_V], corte[MAX_V * MAX_V]; int nf, nc;
    int f = fluxo_maximo(s->rede, o, d, fl, &nf, corte, &nc);
    printf("\n--- Fluxo maximo (Edmonds-Karp) ---\n");
    if (f < 0) { printf("Entrada invalida (origem e destino devem ser diferentes).\n"); return; }
    printf("Fluxo maximo de %s ate %s: %d toneladas por janela\n",
           grafo_rotulo(s->rede, s->hash, o), grafo_rotulo(s->rede, s->hash, d), f);
    if (f == 0) { printf("Nao ha nenhum caminho com capacidade entre os pontos.\n"); return; }
    printf("Conexoes usadas (fluxo/capacidade):\n");
    for (int i = 0; i < nf; i++)
        printf("  %-14s -> %-14s %d/%d\n", grafo_rotulo(s->rede, s->hash, fl[i].u),
               grafo_rotulo(s->rede, s->hash, fl[i].v), fl[i].fluxo, fl[i].capacidade);
    printf("Gargalos (corte minimo - ligacoes que limitam o resultado):\n");
    for (int i = 0; i < nc; i++)
        printf("  %-14s -> %-14s capacidade %d (saturada)\n", grafo_rotulo(s->rede, s->hash, corte[i].u),
               grafo_rotulo(s->rede, s->hash, corte[i].v), corte[i].capacidade);
}

static void opcao_analise(Sistema* s) {
    AnaliseRede r;
    analisar_rede(s->rede, &r);
    printf("\n--- Analise da rede ---\n");
    printf("Vertices: %d | Arestas dirigidas: %d | Ligacoes (pares): %d | Densidade: %.3f\n",
           r.vertices, r.arestas_dirigidas, r.ligacoes, r.densidade);
    printf("Componentes conexos: %d | Isolados: %d\n", r.componentes, r.isolados);
    printf("Ciclos independentes: %d  (rotas alternativas: 0 = a rede e uma arvore, qualquer falha a parte)\n",
           r.ciclos_independentes);
    if (r.vertices > 0)
        printf("Maior hub: %s com %d ligacoes\n", grafo_rotulo(s->rede, s->hash, r.vertice_hub), r.grau_hub);
    if (r.tem_ciclo_dirigido) {
        printf("Ciclo dirigido encontrado (ha caminho de ida e volta): ");
        for (int i = 0; i < r.tam_ciclo; i++) printf("%s -> ", grafo_rotulo(s->rede, s->hash, r.ciclo[i]));
        printf("%s\n", grafo_rotulo(s->rede, s->hash, r.ciclo[0]));
    } else printf("Nao ha ciclos dirigidos.\n");
}

static void opcao_scc(Sistema* s) {
    int comp[MAX_V];
    int k = kosaraju(s->rede, comp);
    exibir_scc(s->rede, s->hash, comp, k);
}

/* ---------- menu ---------- */

static void mostrar_menu(void) {
    printf("\n================ SISTEMA DE MISSOES ESPACIAIS ================\n");
    printf(" CONSULTAS\n");
    printf("  1. Buscar por ID (Hash)\n");
    printf("  2. Buscar por nome exato (Trie x busca sequencial da T1)\n");
    printf("  3. Autocompletar nome por prefixo (Trie)\n");
    printf("  4. Filtrar por beneficio minimo\n");
    printf("  5. Listar por custo crescente (Arvore B)\n");
    printf("  6. Listar por faixa de custo (Arvore B)\n");
    printf("  7. Extremos de custo (T1 e Arvore B)\n");
    printf(" PLANEJAMENTO\n");
    printf("  8. Missao gulosa (T1)\n");
    printf("  9. Missao otima (Programacao Dinamica) com comparativo\n");
    printf(" 10. Cenarios DP x Guloso\n");
    printf(" REDE\n");
    printf(" 11. Menor percurso (Dijkstra)\n");
    printf(" 12. Ordem das atividades (topologica)\n");
    printf(" 13. Conexoes de menor custo (Kruskal)\n");
    printf(" 14. Fluxo maximo (Edmonds-Karp)\n");
    printf(" 15. Analise da rede (ciclos, estrutura)\n");
    printf(" 16. Grupos fortemente conectados (Kosaraju - opcao A)\n");
    printf(" DADOS E METRICAS\n");
    printf(" 17. Trocar arquivo da rede de rotas\n");
    printf(" 18. Trocar arquivo de atividades\n");
    printf(" 19. Metricas das estruturas (Hash, Trie, Arvore B)\n");
    printf(" 20. Desenhar a Arvore B\n");
    printf("  0. Sair\n");
}

int main(int argc, char** argv) {
    Sistema s;
    memset(&s, 0, sizeof s);
    const char* pasta = localizar_pasta_dados(argc > 1 ? argv[1] : NULL);
    if (pasta == NULL) {
        printf("Erro: nao encontrei a pasta 'dados' (com corposCelestes.csv).\n");
        printf("Execute o programa dentro da pasta Trabalho_2, ou passe o caminho: trabalho <pasta_dos_dados>\n");
        return 1;
    }
    snprintf(s.dir, sizeof s.dir, "%s", pasta);
    char caminho[300];

    printf("Iniciando Sistema de Gerenciamento Espacial (Parte 2)...\n");
    printf("Pasta de dados: %s\n\n", s.dir);

    // capacidade inicial pequena de proposito: o re-hashing fica visivel nas metricas
    s.hash = criar_tabela(8);
    s.trie = trie_criar();
    s.arvore = arvore_b_criar(GRAU_MINIMO_ARVORE_B);
    if (!s.hash || !s.trie || !s.arvore) { printf("Erro de memoria.\n"); return 1; }

    caminho_dados(&s, "corposCelestes.csv", caminho, sizeof caminho);
    if (carregar_dados_csv(s.hash, caminho) <= 0) { printf("Sem dados: encerrando.\n"); return 1; }
    indexar(&s);
    exibir_metricas(s.hash);
    arvore_b_exibir_metricas(s.arvore);

    caminho_dados(&s, "rotas.csv", caminho, sizeof caminho);
    carregar_rede(&s, caminho);
    caminho_dados(&s, "atividades.csv", caminho, sizeof caminho);
    carregar_atividades(&s, caminho);
    if (s.rede == NULL) s.rede = grafo_criar();
    if (s.atividades == NULL) s.atividades = grafo_criar();

    int opcao = -1;
    while (opcao != 0) {
        mostrar_menu();
        if (!ler_inteiro("Escolha: ", &opcao)) {
            if (feof(stdin)) break;
            printf("Opcao invalida.\n");
            opcao = -1;
            continue;
        }
        char txt[64];
        switch (opcao) {
        case 1:
            if (ler_linha("ID do destino: ", txt, sizeof txt)) {
                Destino* d = buscar_por_id(s.hash, txt);
                if (d) printf("-> Encontrado: %s (ID: %s) | Custo: %.2f | Beneficio: %.2f | Tipo: %s\n",
                              d->nome, d->id, d->custo, d->beneficio, d->tipo);
                else printf("-> Destino '%s' nao foi encontrado.\n", txt);
            }
            break;
        case 2:
            if (ler_linha("Nome do destino: ", txt, sizeof txt)) {
                Destino* d = trie_buscar(s.trie, txt);
                if (d) printf("-> [Trie] Encontrado: %s (ID: %s) | Custo: %.2f | Beneficio: %.2f\n",
                              d->nome, d->id, d->custo, d->beneficio);
                else printf("-> [Trie] '%s' nao foi encontrado.\n", txt);
                printf("   [Trie] nos visitados: %ld\n", trie_nos_visitados_ultima(s.trie));
                Destino* t1 = pesquisar_por_nome(s.hash, txt);
                printf("   [T1 sequencial] %s (exige case exato e varre %d elementos)\n",
                       t1 ? "encontrou" : "nao encontrou", s.hash->tamanho);
            }
            break;
        case 3:
            if (ler_linha("Prefixo: ", txt, sizeof txt)) autocompletar_nome(s.trie, txt);
            break;
        case 4: {
            double minimo;
            if (ler_real("Beneficio minimo: ", &minimo)) listar_filtrados(s.hash, minimo);
            else printf("Valor invalido digitado.\n");
            break;
        }
        case 5: listar_ordenado_por_custo(s.arvore); break;
        case 6: {
            double a, b;
            if (ler_real("Custo minimo: ", &a) && ler_real("Custo maximo: ", &b)) {
                if (a > b) printf("Faixa invalida (minimo maior que o maximo).\n");
                else listar_faixa_custo(s.arvore, a, b);
            } else printf("Valor invalido digitado.\n");
            break;
        }
        case 7: relatorio_extremos(s.hash); relatorio_extremos_arvore(s.arvore); break;
        case 8: {
            double orc;
            if (ler_real("Orcamento maximo da missao: ", &orc) && orc >= 0) executar_algoritmo_guloso(s.hash, orc);
            else printf("Valor de orcamento invalido.\n");
            break;
        }
        case 9: {
            int c, e;
            if (ler_inteiro("Combustivel disponivel (unidades de 10 Mkm): ", &c) &&
                ler_inteiro("Equipamento disponivel (toneladas): ", &e) && c >= 0 && e >= 0)
                executar_otimizacao_dp(s.hash, s.rede, BASE_ID, c, e);
            else printf("Capacidades invalidas (use inteiros >= 0).\n");
            break;
        }
        case 10: executar_cenarios_dp(s.hash, s.rede, BASE_ID); break;
        case 11: opcao_rota(&s); break;
        case 12: opcao_atividades(&s); break;
        case 13: opcao_mst(&s); break;
        case 14: opcao_fluxo(&s); break;
        case 15: opcao_analise(&s); break;
        case 16: opcao_scc(&s); break;
        case 17:
            if (ler_linha("Arquivo da rede (ex: dados/rotas_conexa.csv): ", txt, sizeof txt) && txt[0]) carregar_rede(&s, txt);
            break;
        case 18:
            if (ler_linha("Arquivo de atividades (ex: dados/atividades_ciclo.csv): ", txt, sizeof txt) && txt[0]) carregar_atividades(&s, txt);
            break;
        case 19:
            exibir_metricas(s.hash);
            trie_exibir_metricas(s.trie);
            arvore_b_exibir_metricas(s.arvore);
            break;
        case 20: arvore_b_exibir_estrutura(s.arvore); break;
        case 0: break;
        default: printf("Opcao invalida.\n");
        }
    }

    grafo_liberar(s.rede);
    grafo_liberar(s.atividades);
    arvore_b_liberar(s.arvore);
    trie_liberar(s.trie);
    liberar_tabela(s.hash);
    printf("\nSistema encerrado. Memoria liberada com sucesso.\n");
    return 0;
}
