// Testes automatizados da Parte 2. Compilar e executar com:  make test
// (rode a partir da pasta Trabalho_2: os testes de integracao leem dados/*.csv)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../hash.h"
#include "../dados.h"
#include "../trie.h"
#include "../arvore_b.h"
#include "../grafo.h"
#include "../redes.h"
#include "../scc.h"
#include "../otimizacao.h"
#include "../util.h"

static int total = 0, falhas = 0;
#define CHECK(cond, msg) do { total++; if (!(cond)) { falhas++; \
    printf("  [FALHOU] %s (linha %d)\n", msg, __LINE__); } } while (0)
#define SECAO(nome) printf("\n== %s ==\n", nome)
#define IGUAL(a, b) (fabs((a) - (b)) < 1e-6)

static Destino destino(const char* id, double custo) {
    Destino d; memset(&d, 0, sizeof d);
    strncpy(d.id, id, sizeof d.id - 1); strncpy(d.nome, id, sizeof d.nome - 1);
    d.custo = custo; d.beneficio = 1;
    return d;
}

// grafo com vertices "0".."n-1"
static Grafo* novo_grafo(int n) {
    Grafo* g = grafo_criar();
    char id[16];
    for (int i = 0; i < n; i++) { snprintf(id, sizeof id, "%d", i); grafo_adicionar_vertice(g, id); }
    return g;
}
#define ARESTA(g, u, v, c, cap) grafo_adicionar_aresta(g, u, v, c, cap)

/* ------------------------------------------------------------------ */
static void teste_hash(void) {
    SECAO("Tabela Hash (re-hashing, colisoes, duplicados)");
    TabelaHash* th = criar_tabela(4);
    char id[16];
    for (int i = 0; i < 200; i++) { snprintf(id, sizeof id, "d%d", i); inserir(th, destino(id, i + 1)); }
    CHECK(th->tamanho == 200, "200 elementos inseridos");
    CHECK(th->rehashes >= 5, "houve re-hashings");
    CHECK((double)th->tamanho / th->capacidade <= FATOR_CARGA_MAXIMO, "fator de carga respeitado");
    int todos = 1;
    for (int i = 0; i < 200; i++) { snprintf(id, sizeof id, "d%d", i); if (!buscar_por_id(th, id)) todos = 0; }
    CHECK(todos, "todos os elementos continuam encontraveis apos os re-hashings");
    CHECK(buscar_por_id(th, "inexistente") == NULL, "busca por id inexistente devolve NULL");
    CHECK(th->realocacoes <= 2L * th->tamanho, "custo total dos re-hashings <= 2n (amortizado O(1))");
    CHECK(inserir(th, destino("d7", 999)) == 0 && th->tamanho == 200, "id repetido atualiza sem duplicar");
    CHECK(buscar_por_id(th, "d7")->custo == 999, "valor do id repetido foi atualizado");
    liberar_tabela(th);
}

static void teste_trie(void) {
    SECAO("Trie (busca exata, prefixo, nos visitados)");
    Trie* t = trie_criar();
    const char* nomes[] = {"Moon", "Mars", "Mercury", "Phobos", "Pluto", "1Ceres"};
    for (int i = 0; i < 6; i++) trie_inserir(t, nomes[i], destino(nomes[i], i));
    CHECK(trie_total_palavras(t) == 6, "6 palavras");
    CHECK(trie_inserir(t, "MOON", destino("moon2", 9)) == 0 && trie_total_palavras(t) == 6,
          "mesma palavra com outra caixa nao duplica");
    CHECK(trie_inserir(t, "", destino("x", 0)) == -1, "palavra vazia e invalida");
    Destino* d = trie_buscar(t, "mars");
    CHECK(d != NULL && strcmp(d->id, "Mars") == 0, "busca exata ignora maiusculas");
    CHECK(trie_nos_visitados_ultima(t) == 5, "busca de 'mars' visita raiz + 4 nos = 5");
    CHECK(trie_buscar(t, "marte") == NULL, "palavra inexistente");
    CHECK(trie_buscar(t, "ma") == NULL, "prefixo que nao e palavra completa nao e encontrado");
    Destino res[10];
    int n = trie_buscar_prefixo(t, "m", res, 10);
    CHECK(n == 3, "prefixo 'm' acha 3 nomes");
    CHECK(n == 3 && strcmp(res[0].id, "Mars") == 0 && strcmp(res[1].id, "Mercury") == 0
          && strcmp(res[2].id, "moon2") == 0, "resultados em ordem alfabetica");
    CHECK(trie_buscar_prefixo(t, "zz", res, 10) == 0, "prefixo sem resultados");
    CHECK(trie_buscar_prefixo(t, "", res, 10) == 6, "prefixo vazio lista tudo");
    CHECK(trie_buscar_prefixo(t, "m", res, 2) == 3, "com 'max' menor, devolve o total real");
    CHECK(trie_nos_visitados_total(t) > 0, "contador acumulado de nos visitados");
    trie_liberar(t);
}

static void teste_arvore_b(void) {
    SECAO("Arvore B (invariantes, splits, altura, faixa)");
    int graus[] = {2, 3, 5};
    for (int gi = 0; gi < 3; gi++) {
        ArvoreB* a = arvore_b_criar(graus[gi]);
        int N = 500;
        int* chaves = (int*) malloc(N * sizeof(int));
        for (int i = 0; i < N; i++) chaves[i] = i + 1;
        srand(777 + gi);
        for (int i = N - 1; i > 0; i--) { int j = rand() % (i + 1); int x = chaves[i]; chaves[i] = chaves[j]; chaves[j] = x; }
        char id[16];
        for (int i = 0; i < N; i++) { snprintf(id, sizeof id, "k%d", chaves[i]); arvore_b_inserir(a, chaves[i], destino(id, chaves[i])); }
        CHECK(arvore_b_total_chaves(a) == N, "todas as chaves inseridas");
        CHECK(arvore_b_valida(a), "invariantes da Arvore B (ordem, tamanhos, folhas no mesmo nivel)");
        CHECK(arvore_b_splits(a) > 0 && arvore_b_altura(a) >= 2, "houve splits e a altura cresceu");
        CHECK(arvore_b_listar_ordenado(a, 0) == N, "percurso em ordem devolve N chaves");
        Destino* mn = arvore_b_minimo(a); Destino* mx = arvore_b_maximo(a);
        CHECK(mn && IGUAL(mn->custo, 1) && mx && IGUAL(mx->custo, N), "minimo e maximo");
        CHECK(arvore_b_buscar(a, 250) != NULL && arvore_b_buscar(a, N + 1) == NULL, "busca exata");
        CHECK(arvore_b_listar_intervalo(a, 100, 199, 0) == 100, "faixa [100,199] tem 100 chaves");
        long visit_faixa = arvore_b_nos_visitados_ultima(a);
        arvore_b_listar_ordenado(a, 0);
        CHECK(visit_faixa < arvore_b_nos_visitados_ultima(a), "consulta por faixa visita menos nos que o percurso completo");
        CHECK(arvore_b_listar_intervalo(a, 600, 700, 0) == 0, "faixa vazia");
        CHECK(arvore_b_listar_intervalo(a, 50, 10, 0) == 0, "faixa invertida devolve 0");
        free(chaves);
        arvore_b_liberar(a);
    }
    ArvoreB* v = arvore_b_criar(2);
    CHECK(arvore_b_minimo(v) == NULL && arvore_b_listar_ordenado(v, 0) == 0, "arvore vazia");
    arvore_b_inserir(v, 5, destino("a", 5)); arvore_b_inserir(v, 5, destino("b", 5));
    CHECK(arvore_b_listar_ordenado(v, 0) == 2 && arvore_b_valida(v), "chaves duplicadas sao aceitas");
    arvore_b_liberar(v);
    ArvoreB* t1 = arvore_b_criar(2);
    for (int i = 1; i <= 3; i++) arvore_b_inserir(t1, i, destino("x", i));
    CHECK(arvore_b_splits(t1) == 0 && arvore_b_altura(t1) == 1, "3 chaves (t=2) cabem na raiz: 0 splits");
    arvore_b_inserir(t1, 4, destino("x", 4));
    CHECK(arvore_b_splits(t1) == 1 && arvore_b_altura(t1) == 2, "4a chave forca 1 split e altura 2");
    arvore_b_liberar(t1);
}

static void teste_dijkstra(void) {
    SECAO("Dijkstra (menor percurso)");
    Grafo* g = novo_grafo(6);
    ARESTA(g, 0, 1, 7, 1); ARESTA(g, 0, 2, 9, 1); ARESTA(g, 0, 5, 14, 1);
    ARESTA(g, 1, 2, 10, 1); ARESTA(g, 1, 3, 15, 1); ARESTA(g, 2, 3, 11, 1);
    ARESTA(g, 2, 5, 2, 1); ARESTA(g, 3, 4, 6, 1); ARESTA(g, 5, 4, 9, 1);
    int cam[MAX_V], tam; double ac[MAX_V];
    CHECK(menor_caminho(g, 0, 4, cam, &tam, ac) == 1, "existe caminho 0->4");
    CHECK(IGUAL(ac[tam - 1], 20), "custo minimo 0->4 = 20 (exemplo classico)");
    CHECK(tam == 4 && cam[0] == 0 && cam[1] == 2 && cam[2] == 5 && cam[3] == 4, "percurso 0-2-5-4");
    CHECK(menor_caminho(g, 4, 0, cam, &tam, ac) == 0, "grafo dirigido: 4->0 nao existe");
    CHECK(menor_caminho(g, 2, 2, cam, &tam, ac) == 1 && tam == 1 && IGUAL(ac[0], 0), "origem == destino: custo 0");
    CHECK(menor_caminho(g, -1, 2, cam, &tam, ac) == -1 && menor_caminho(g, 0, 99, cam, &tam, ac) == -1,
          "indices invalidos");
    Grafo* iso = novo_grafo(3);  ARESTA(iso, 0, 1, 1, 1);
    CHECK(menor_caminho(iso, 0, 2, cam, &tam, ac) == 0, "vertice isolado: sem percurso");
    Grafo* neg = novo_grafo(2);
    CHECK(ARESTA(neg, 0, 1, -3, 1) == 0, "aresta de custo negativo e rejeitada");
    Grafo* zero = novo_grafo(3); ARESTA(zero, 0, 1, 0, 1); ARESTA(zero, 1, 2, 0, 1);
    CHECK(menor_caminho(zero, 0, 2, cam, &tam, ac) == 1 && IGUAL(ac[tam - 1], 0), "arestas de custo zero");
    grafo_liberar(g); grafo_liberar(iso); grafo_liberar(neg); grafo_liberar(zero);
}

static void teste_topologica(void) {
    SECAO("Ordenacao topologica e ciclos");
    Grafo* g = novo_grafo(6);
    ARESTA(g, 5, 2, 1, 0); ARESTA(g, 5, 0, 1, 0); ARESTA(g, 4, 0, 1, 0);
    ARESTA(g, 4, 1, 1, 0); ARESTA(g, 2, 3, 1, 0); ARESTA(g, 3, 1, 1, 0);
    int ordem[MAX_V], pos[MAX_V];
    int q = ordenacao_topologica(g, ordem);
    CHECK(q == 6, "DAG: todos os vertices ordenados");
    for (int i = 0; i < q; i++) pos[ordem[i]] = i;
    int ok = 1;
    for (int u = 0; u < 6; u++) for (Aresta* e = g->adj[u]; e; e = e->prox) if (pos[u] > pos[e->destino]) ok = 0;
    CHECK(ok, "toda dependencia u->v tem u antes de v");
    int ciclo[MAX_V], tam;
    CHECK(!encontrar_ciclo(g, ciclo, &tam), "DAG nao tem ciclo");
    ARESTA(g, 1, 5, 1, 0);          // fecha ciclo 5->2->3->1->5
    CHECK(ordenacao_topologica(g, ordem) < 6, "com ciclo nao ha ordem completa");
    CHECK(encontrar_ciclo(g, ciclo, &tam) && tam >= 2, "ciclo identificado");
    int valido = 1;
    for (int i = 0; i < tam; i++) {
        int u = ciclo[i], v = ciclo[(i + 1) % tam], achou = 0;
        for (Aresta* e = g->adj[u]; e; e = e->prox) if (e->destino == v) achou = 1;
        if (!achou) valido = 0;
    }
    CHECK(valido, "o ciclo devolvido e realmente um ciclo do grafo");
    Grafo* lacos = novo_grafo(1); ARESTA(lacos, 0, 0, 1, 0);
    CHECK(encontrar_ciclo(lacos, ciclo, &tam) && tam == 1, "autoaresta e ciclo");
    Grafo* vazio = grafo_criar();
    CHECK(ordenacao_topologica(vazio, ordem) == 0, "grafo vazio");
    grafo_liberar(g); grafo_liberar(lacos); grafo_liberar(vazio);
}

static void teste_kruskal(void) {
    SECAO("Kruskal (arvore geradora minima)");
    Grafo* g = novo_grafo(6);
    int E[][3] = {{0,1,4},{0,2,3},{1,2,1},{1,3,2},{2,3,4},{3,4,2},{4,5,6}};
    for (int i = 0; i < 7; i++) { ARESTA(g, E[i][0], E[i][1], E[i][2], 1); ARESTA(g, E[i][1], E[i][0], E[i][2], 1); }
    ArestaMST sel[MAX_V]; int qtd, comp; double custo;
    CHECK(arvore_geradora_minima(g, sel, &qtd, &custo, &comp) == 0, "executou");
    CHECK(qtd == 5 && comp == 1, "n-1 arestas e 1 componente");
    CHECK(IGUAL(custo, 14), "custo total 14");
    Grafo* d = novo_grafo(5);       // duas componentes: {0,1,2} e {3,4}
    ARESTA(d, 0, 1, 1, 1); ARESTA(d, 1, 2, 2, 1); ARESTA(d, 3, 4, 5, 1);
    CHECK(arvore_geradora_minima(d, sel, &qtd, &custo, &comp) == 0 && comp == 2 && qtd == 3 && IGUAL(custo, 8),
          "grafo desconexo: floresta com 2 componentes e custo 8");
    Grafo* v = grafo_criar();
    CHECK(arvore_geradora_minima(v, sel, &qtd, &custo, &comp) == -1, "grafo vazio e invalido");
    Grafo* u = novo_grafo(1);
    CHECK(arvore_geradora_minima(u, sel, &qtd, &custo, &comp) == 0 && qtd == 0 && comp == 1, "1 vertice");
    grafo_liberar(g); grafo_liberar(d); grafo_liberar(v); grafo_liberar(u);
}

static void teste_fluxo(void) {
    SECAO("Fluxo maximo (Edmonds-Karp)");
    Grafo* g = novo_grafo(6);       // exemplo classico (CLRS): fluxo maximo = 23
    ARESTA(g,0,1,0,16); ARESTA(g,0,2,0,13); ARESTA(g,1,2,0,10); ARESTA(g,2,1,0,4);
    ARESTA(g,1,3,0,12); ARESTA(g,3,2,0,9); ARESTA(g,2,4,0,14); ARESTA(g,4,3,0,7);
    ARESTA(g,3,5,0,20); ARESTA(g,4,5,0,4);
    ArestaFluxo fl[MAX_V * MAX_V], corte[MAX_V * MAX_V]; int nf, nc;
    int f = fluxo_maximo(g, 0, 5, fl, &nf, corte, &nc);
    CHECK(f == 23, "fluxo maximo = 23 (exemplo classico)");
    int soma = 0; for (int i = 0; i < nc; i++) soma += corte[i].capacidade;
    CHECK(soma == f, "capacidade do corte minimo == fluxo maximo (teorema max-flow min-cut)");
    int saida = 0, entrada = 0;
    for (int i = 0; i < nf; i++) { if (fl[i].u == 0) saida += fl[i].fluxo; if (fl[i].v == 5) entrada += fl[i].fluxo; }
    CHECK(saida == f && entrada == f, "fluxo liquido sai da origem e chega ao destino");
    int respeita = 1;
    for (int i = 0; i < nf; i++) if (fl[i].fluxo > fl[i].capacidade) respeita = 0;
    CHECK(respeita, "nenhuma ligacao excede sua capacidade");
    CHECK(fluxo_maximo(g, 5, 0, fl, &nf, corte, &nc) == 0, "sentido inverso sem capacidade: fluxo 0");
    CHECK(fluxo_maximo(g, 2, 2, fl, &nf, corte, &nc) == -1, "origem == destino e invalido");
    CHECK(fluxo_maximo(g, 0, 40, fl, &nf, corte, &nc) == -1, "indice fora da faixa");
    Grafo* p = novo_grafo(2); ARESTA(p, 0, 1, 0, 5); ARESTA(p, 0, 1, 0, 7);
    CHECK(fluxo_maximo(p, 0, 1, fl, &nf, corte, &nc) == 12, "arestas paralelas somam capacidade");
    grafo_liberar(g); grafo_liberar(p);
}

static void teste_kosaraju(void) {
    SECAO("Kosaraju (grupos fortemente conectados)");
    int comp[MAX_V];
    Grafo* g = novo_grafo(8);       // {0,1,2} {3,4} {5,6} {7}
    ARESTA(g,0,1,1,0); ARESTA(g,1,2,1,0); ARESTA(g,2,0,1,0); ARESTA(g,2,3,1,0);
    ARESTA(g,3,4,1,0); ARESTA(g,4,3,1,0); ARESTA(g,4,5,1,0); ARESTA(g,5,6,1,0);
    ARESTA(g,6,5,1,0); ARESTA(g,6,7,1,0);
    int k = kosaraju(g, comp);
    CHECK(k == 4, "4 grupos");
    CHECK(comp[0] == comp[1] && comp[1] == comp[2], "{0,1,2} juntos");
    CHECK(comp[3] == comp[4] && comp[5] == comp[6], "{3,4} e {5,6} juntos");
    CHECK(comp[0] != comp[3] && comp[3] != comp[5] && comp[5] != comp[7], "grupos distintos separados");
    int topo = 1;
    for (int u = 0; u < g->n; u++) for (Aresta* e = g->adj[u]; e; e = e->prox)
        if (comp[u] != comp[e->destino] && comp[u] > comp[e->destino]) topo = 0;
    CHECK(topo, "numeracao dos grupos segue a ordem topologica do grafo condensado");
    Grafo* anel = novo_grafo(5);
    for (int i = 0; i < 5; i++) ARESTA(anel, i, (i + 1) % 5, 1, 0);
    CHECK(kosaraju(anel, comp) == 1, "anel: todos no mesmo grupo");
    Grafo* cad = novo_grafo(4);
    for (int i = 0; i < 3; i++) ARESTA(cad, i, i + 1, 1, 0);
    CHECK(kosaraju(cad, comp) == 4, "cadeia (DAG): cada vertice e um grupo");
    Grafo* iso = novo_grafo(3);
    CHECK(kosaraju(iso, comp) == 3, "sem arestas: cada vertice isolado");
    Grafo* vazio = grafo_criar();
    CHECK(kosaraju(vazio, comp) == 0, "grafo vazio");
    grafo_liberar(g); grafo_liberar(anel); grafo_liberar(cad); grafo_liberar(iso); grafo_liberar(vazio);
}

/* ---------------- Programacao Dinamica x forca bruta ---------------- */

static int solucao_viavel(const ItemMissao* it, int n, const SolucaoMissao* s, int cc, int ce) {
    int c = 0, e = 0, usado[MAX_ITENS + 1] = {0}, gr[64] = {0};
    double v = 0;
    for (int i = 0; i < s->qtd; i++) {
        int k = s->escolhidos[i];
        if (k < 0 || k >= n || usado[k]) return 0;
        usado[k] = 1;
        c += it[k].combustivel; e += it[k].equipamento; v += it[k].beneficio;
        if (it[k].grupo > 0) { if (gr[it[k].grupo]++) return 0; }   // dois itens do mesmo grupo
    }
    return c <= cc && e <= ce && c == s->combustivel_usado && e == s->equipamento_usado && IGUAL(v, s->valor);
}

static void teste_dp(void) {
    SECAO("Programacao Dinamica (otimizacao de missao)");
    srand(2026);
    int iguais = 0, viaveis = 0, gulosoNaoSuperaDP = 0, gulosoPior = 0, instancias = 400;
    for (int t = 0; t < instancias; t++) {
        int n = 1 + rand() % 11;
        ItemMissao it[MAX_ITENS];
        for (int i = 0; i < n; i++) {
            snprintf(it[i].id, sizeof it[i].id, "i%d", i); strcpy(it[i].nome, it[i].id);
            it[i].combustivel = rand() % 30; it[i].equipamento = rand() % 20;
            it[i].beneficio = (double)(rand() % 500) / 4.0;
            it[i].grupo = (rand() % 3 == 0) ? 1 + rand() % 3 : 0;
        }
        int cc = rand() % 80, ce = rand() % 50;
        SolucaoMissao dp = otimizar_missao_dp(it, n, cc, ce);
        SolucaoMissao fb = otimizar_missao_forca_bruta(it, n, cc, ce);
        SolucaoMissao gl = otimizar_missao_guloso(it, n, cc, ce);
        if (dp.status == 0 && IGUAL(dp.valor, fb.valor)) iguais++;
        if (solucao_viavel(it, n, &dp, cc, ce)) viaveis++;
        if (gl.valor <= dp.valor + 1e-9) gulosoNaoSuperaDP++;
        if (gl.valor < dp.valor - 1e-9) gulosoPior++;
    }
    CHECK(iguais == instancias, "DP == forca bruta em 400 instancias aleatorias (valor otimo)");
    CHECK(viaveis == instancias, "solucao da DP sempre respeita recursos, grupos e valor reportado");
    CHECK(gulosoNaoSuperaDP == instancias, "guloso nunca supera a solucao exata");
    CHECK(gulosoPior > 0, "existem instancias em que o guloso e estritamente pior que a DP");
    printf("  (guloso foi estritamente pior em %d de %d instancias)\n", gulosoPior, instancias);

    ItemMissao um[2];
    strcpy(um[0].id, "a"); strcpy(um[0].nome, "a"); um[0].combustivel = 5; um[0].equipamento = 5; um[0].beneficio = 10; um[0].grupo = 0;
    um[1] = um[0]; strcpy(um[1].id, "b"); um[1].beneficio = 7; um[1].grupo = 0;
    SolucaoMissao s = otimizar_missao_dp(um, 2, 0, 0);
    CHECK(s.status == 0 && s.qtd == 0 && IGUAL(s.valor, 0), "capacidade zero: nada e escolhido");
    s = otimizar_missao_dp(um, 2, 4, 100);
    CHECK(s.qtd == 0, "nenhum item cabe em combustivel");
    s = otimizar_missao_dp(um, 2, 10, 10);
    CHECK(s.qtd == 2 && IGUAL(s.valor, 17), "cabem os dois itens exatamente (capacidade == soma)");
    s = otimizar_missao_dp(um, 0, 10, 10);
    CHECK(s.status == 0 && s.qtd == 0, "zero itens");
    s = otimizar_missao_dp(um, 2, -1, 10);
    CHECK(s.status == -1, "capacidade negativa e invalida");
    um[1].beneficio = -3;
    s = otimizar_missao_dp(um, 2, 10, 10);
    CHECK(s.status == -1, "beneficio negativo e invalido");
    s = otimizar_missao_dp(NULL, 2, 10, 10);
    CHECK(s.status == -1, "ponteiro nulo e invalido");
    um[1].beneficio = 7;
    s = otimizar_missao_dp(um, 2, 2000000000, 2000000000);
    CHECK(s.status == -2, "instancia gigante e recusada sem estourar a memoria");

    // caso classico em que o guloso por razao falha
    ItemMissao c[3];
    for (int i = 0; i < 3; i++) { snprintf(c[i].id, 8, "c%d", i); strcpy(c[i].nome, c[i].id); c[i].grupo = 0; c[i].equipamento = 0; }
    c[0].combustivel = 1;  c[0].beneficio = 10;  // razao 10
    c[1].combustivel = 5;  c[1].beneficio = 49;  // razao 9.8
    c[2].combustivel = 5;  c[2].beneficio = 49;
    SolucaoMissao d2 = otimizar_missao_dp(c, 3, 10, 0), g2 = otimizar_missao_guloso(c, 3, 10, 0);
    CHECK(IGUAL(d2.valor, 98) && IGUAL(g2.valor, 59), "mochila: DP=98 x guloso=59 (guloso pega o de maior razao e perde o resto)");
}

/* ---------------- Integracao com os dados reais ---------------- */

// monta "<pasta dados>/<arquivo>" em um buffer estatico
static const char* dados_path(const char* pasta, const char* arquivo) {
    static char buf[4][400];
    static int k = 0;
    k = (k + 1) % 4;
    snprintf(buf[k], sizeof buf[k], "%s/%s", pasta, arquivo);
    return buf[k];
}

static void teste_integracao(void) {
    SECAO("Integracao (dados/*.csv reais)");
    const char* pasta = localizar_pasta_dados(NULL);
    if (pasta == NULL) {
        CHECK(0, "pasta 'dados' nao encontrada: execute a partir de Trabalho_2 (ex: make test ou testar.bat)");
        printf("  (testes de integracao pulados: nao ha como carregar os CSV)\n");
        return;
    }
    printf("  usando a pasta de dados: %s\n", pasta);

    TabelaHash* th = criar_tabela(8);
    int n = carregar_dados_csv(th, dados_path(pasta, "corposCelestes.csv"));
    CHECK(n == 16 && th->tamanho == 16, "16 corpos carregados na Hash");
    if (th->tamanho != 16) {                    // CSV alterado/corrompido: nao continua em cascata
        printf("  (integracao interrompida: corposCelestes.csv nao tem os 16 corpos esperados)\n");
        liberar_tabela(th);
        return;
    }
    CHECK(th->rehashes >= 1, "a carga dos dados dispara re-hashing a partir de capacidade 8");
    CHECK(buscar_por_id(th, "mars") != NULL && IGUAL(buscar_por_id(th, "mars")->custo, 227939200), "busca por id na Hash");
    CHECK(carregar_dados_csv(th, dados_path(pasta, "nao_existe.csv")) == -1, "arquivo inexistente nao derruba o programa");

    Trie* tr = trie_criar(); ArvoreB* ab = arvore_b_criar(2);
    for (int i = 0; i < th->capacidade; i++)
        for (No* p = th->vetor[i]; p; p = p->proximo) { trie_inserir(tr, p->dado.nome, p->dado); arvore_b_inserir(ab, p->dado.custo, p->dado); }
    Destino* lua = trie_buscar(tr, "moon");
    CHECK(lua != NULL && strcmp(lua->id, "lune") == 0, "Trie acha 'Moon' (id lune)");
    CHECK(arvore_b_valida(ab) && arvore_b_total_chaves(ab) == 16 && arvore_b_splits(ab) >= 1, "Arvore B com os 16 corpos");
    Destino* menor = arvore_b_minimo(ab); Destino* maior = arvore_b_maximo(ab);
    CHECK(menor != NULL && maior != NULL && strcmp(menor->id, "vanth") == 0 && strcmp(maior->id, "eris") == 0,
          "extremos de custo: Vanth e Eris");

    Grafo* rede = grafo_criar();
    grafo_adicionar_destinos(rede, th);
    CHECK(grafo_carregar_csv(rede, th, dados_path(pasta, "rotas.csv")) == 37, "rotas.csv: 37 arestas dirigidas");
    int terre = grafo_indice(rede, "terre"), eris = grafo_indice(rede, "eris"), pluton = grafo_indice(rede, "pluton");
    CHECK(terre >= 0 && eris >= 0 && pluton >= 0, "vertices terre, eris e pluton existem na rede");
    if (terre < 0 || eris < 0 || pluton < 0) {  // sem os vertices o resto nao faz sentido
        grafo_liberar(rede); trie_liberar(tr); arvore_b_liberar(ab); liberar_tabela(th);
        return;
    }
    int cam[MAX_V], tam; double ac[MAX_V];
    CHECK(menor_caminho(rede, terre, pluton, cam, &tam, ac) == 1 && IGUAL(ac[tam - 1], 5906.842) && tam == 6,
          "Terra->Plutao: custo 5906.842 em 5 escalas");
    CHECK(menor_caminho(rede, terre, eris, cam, &tam, ac) == 1, "Terra->Eris existe");
    CHECK(menor_caminho(rede, eris, terre, cam, &tam, ac) == 0, "Eris->Terra NAO existe (rota so de ida)");
    ArestaMST sel[MAX_V]; int qtd, comp; double custo;
    arvore_geradora_minima(rede, sel, &qtd, &custo, &comp);
    CHECK(qtd == 15 && comp == 1 && IGUAL(custo, 10758.75), "MST: 15 ligacoes, custo 10758.750");
    static ArestaFluxo fl[MAX_V * MAX_V], corte[MAX_V * MAX_V]; int nf, nc;
    int f = fluxo_maximo(rede, terre, pluton, fl, &nf, corte, &nc);
    CHECK(f == 59 && nc == 1 && corte[0].capacidade == 59, "Fluxo Terra->Plutao = 59, gargalo unico Urano->Netuno");
    int comps[MAX_V];
    CHECK(kosaraju(rede, comps) == 2 && comps[eris] != comps[terre], "Kosaraju: grupo grande + Eris isolada");
    AnaliseRede an; analisar_rede(rede, &an);
    CHECK(an.componentes == 1 && an.ciclos_independentes == 4 && an.ligacoes == 19, "analise: 19 ligacoes, 4 ciclos independentes");

    Grafo* conexa = grafo_criar(); grafo_adicionar_destinos(conexa, th);
    grafo_carregar_csv(conexa, th, dados_path(pasta, "rotas_conexa.csv"));
    CHECK(kosaraju(conexa, comps) == 1, "rotas_conexa.csv: um unico grupo");
    CHECK(menor_caminho(conexa, grafo_indice(conexa, "eris"), grafo_indice(conexa, "terre"), cam, &tam, ac) == 1,
          "na rede conexa Eris->Terra existe");

    Grafo* ativ = grafo_criar();
    grafo_carregar_csv(ativ, NULL, dados_path(pasta, "atividades.csv"));
    int ordem[MAX_V];
    CHECK(ordenacao_topologica(ativ, ordem) == ativ->n && ativ->n == 11, "atividades.csv: ordem valida com 11 atividades");
    Grafo* ciclo = grafo_criar();
    grafo_carregar_csv(ciclo, NULL, dados_path(pasta, "atividades_ciclo.csv"));
    CHECK(ordenacao_topologica(ciclo, ordem) < ciclo->n, "atividades_ciclo.csv: dependencia circular detectada");

    Grafo* fantasma = grafo_criar(); grafo_adicionar_destinos(fantasma, th);
    FILE* f2 = fopen("rede_invalida.tmp", "w");        // arquivo temporario na pasta atual
    if (f2) {
        fputs("origem,destino,custo,capacidade,bidirecional\nterre,narnia,10,5,1\nterre,mars,abc,5,1\nterre,mars,-4,5,1\nterre,mars,10,5,1\n", f2);
        fclose(f2);
        CHECK(grafo_carregar_csv(fantasma, th, "rede_invalida.tmp") == 2, "linhas invalidas (destino inexistente, custo ruim, negativo) sao ignoradas");
        remove("rede_invalida.tmp");
    }

    ItemMissao itens[MAX_ITENS];
    int ni = montar_itens_missao(th, rede, "terre", itens, MAX_ITENS, 0);
    CHECK(ni == 15, "15 candidatos (a base nao e destino)");
    SolucaoMissao dp = otimizar_missao_dp(itens, ni, 600, 250), gl = otimizar_missao_guloso(itens, ni, 600, 250);
    CHECK(IGUAL(dp.valor, 153516.1) && IGUAL(gl.valor, 136419.1), "missao (600,250): DP = 153516.1 x guloso = 136419.1");
    CHECK(solucao_viavel(itens, ni, &dp, 600, 250), "solucao real da DP e viavel");

    grafo_liberar(rede); grafo_liberar(conexa); grafo_liberar(ativ); grafo_liberar(ciclo); grafo_liberar(fantasma);
    trie_liberar(tr); arvore_b_liberar(ab); liberar_tabela(th);
}

int main(void) {
    printf("=========== TESTES DA PARTE 2 ===========\n");
    teste_hash();
    teste_trie();
    teste_arvore_b();
    teste_dijkstra();
    teste_topologica();
    teste_kruskal();
    teste_fluxo();
    teste_kosaraju();
    teste_dp();
    teste_integracao();
    printf("\n=========================================\n");
    printf("%d verificacoes | %d falha(s)\n", total, falhas);
    printf(falhas == 0 ? "TODOS OS TESTES PASSARAM\n" : "HA TESTES FALHANDO\n");
    return falhas == 0 ? 0 : 1;
}
