# Crônicas do Espaço: Planejamento Algorítmico de Missões

**Autor:** Lucas Simoes Peter

Sistema de Gerenciamento e Planejamento de Missões Espaciais em C. Este README consolida as duas etapas do trabalho:

| Pasta | Conteúdo |
|---|---|
| `Trabalho_1/` | Parte 1: Tabela Hash, consultas e algoritmo guloso  |
| `Trabalho_2/` | Parte 2: evolução do sistema: 3 estruturas avançadas, programação dinâmica, rede de exploração, Kosaraju, testes |

---

## 1. Compilação e execução

Requer apenas um compilador C (gcc/MinGW). O programa e os testes localizam sozinhos a pasta `dados/`, então funcionam mesmo se forem executados da raiz do repositório ou de `Trabalho_2/tests`.

**Windows (recomendado): dê duplo clique ou execute pelo terminal:**
```bat
Trabalho_2\compilar.bat     :: gera trabalho.exe
Trabalho_2\testar.bat       :: compila e executa os testes
```

**Linux / macOS / MinGW com make** (dentro de `Trabalho_2`):
```bash
make            # gera ./trabalho
make test       # gera e executa a suíte de testes
```

**Manual (qualquer sistema)**: é preciso compilar **todos** os `.c` juntos:
```bash
gcc -std=c99 -Wall -Wextra -I. -o trabalho main.c util.c hash.c dados.c trie.c arvore_b.c consultas.c guloso.c grafo.c redes.c scc.c otimizacao.c
gcc -std=c99 -Wall -Wextra -I. -o testes tests/testes.c util.c hash.c dados.c trie.c arvore_b.c consultas.c guloso.c grafo.c redes.c scc.c otimizacao.c
```

> **Atenção (VS Code):** o botão padrão "build active file" compila **somente o arquivo aberto**, o que gera erros como `hash.h: No such file` ou `undefined reference` ao abrir `tests/testes.c` ou `main.c`. Use os `.bat`, o `make` ou os comandos acima.

O programa abre um menu numerado (consultas, planejamento, rede, métricas). Os arquivos de dados ficam em `Trabalho_2/dados/`:

| Arquivo | Uso |
|---|---|
| `corposCelestes.csv` | 16 corpos (id, nome, custo, benefício, tipo, equipamento, grupo) |
| `rotas.csv` | rede de rotas (origem, destino, custo, capacidade, bidirecional) |
| `rotas_conexa.csv` | mesma rede com todos os enlaces bidirecionais (demonstra "um único grupo" no Kosaraju) |
| `atividades.csv` / `atividades_ciclo.csv` | dependências da missão (válida / com dependência circular) |

---

## 2. Arquitetura e evolução do sistema (Seção 9.1)

### 2.1 Fonte de dados
- **API:** The Solar System OpenData (`https://api.le-systeme-solaire.net`), dados reais de planetas, luas e planetas anões em JSON.
- **Justificativa:** traz atributos físicos e orbitais estruturados (raio, semieixo maior) que sustentam as métricas de custo e benefício.
- **Endpoint:** `GET /rest/bodies/`
- **Requisição:** `curl -X GET "https://api.le-systeme-solaire.net/rest/bodies/" -o planetas.json`
- **Campos usados:** `id`, `englishName`, `semimajorAxis` (→ custo), `meanRadius` (→ benefício).
- **Modalidade:** Consumo Estático (Nível 2). Os dados foram coletados previamente e convertidos para CSV; o programa não faz requisições de rede.
- **Alteração na Parte 2:** foi incluída a **Terra** (`terre`, mesmo endpoint) como **base de operações** das missões.

### 2.2 Módulos e responsabilidades

| Módulo | Responsabilidade | Parte |
|---|---|---|
| `dados.c/.h` | leitura e validação do CSV, mapeamento para `Destino` | 1 (ampliado) |
| `hash.c/.h` | Tabela Hash (encadeamento separado + **re-hashing**) | 1 (ampliado) |
| `trie.c/.h` | Trie sobre os nomes (autocompletar) | 2 |
| `arvore_b.c/.h` | Árvore B por custo (listagem ordenada, faixa, extremos) | 2 |
| `consultas.c/.h` | consultas T1 + consultas apoiadas em Trie e Árvore B | 1 + 2 |
| `guloso.c/.h` | missão gulosa (T1) | 1 |
| `otimizacao.c/.h` | programação dinâmica + comparativo com guloso + integração | 2 |
| `grafo.c/.h` | grafo dirigido ponderado (lista de adjacência) e leitura de rotas | 2 |
| `redes.c/.h` | Dijkstra, ordenação topológica, Kruskal, fluxo máximo, análise | 2 |
| `scc.c/.h` | Kosaraju (funcionalidade adicional, Opção A) | 2 |
| `util.c/.h` | leitura segura do teclado, split de CSV, localização da pasta `dados/` | 2 |
| `main.c` | menu e orquestração | 1 → 2 |

### 2.3 Alterações desde a Parte 1 (e por quê)
1. **Re-hashing implementado.** O README da Parte 1 descrevia o redimensionamento, mas a tabela era de tamanho fixo. Agora ela dobra a capacidade quando o fator de carga passa de 0,75, religando os nós sem realocá-los (ponteiros `Destino*` continuam válidos). Foram adicionadas as métricas `rehashes` e `realocacoes`.
2. **`Destino` ampliado:** `tipo`, `equipamento` (t) e `grupo` (exclusão mútua), necessários à otimização de recursos.
3. **`inserir` passou a devolver `int`** (1 = novo, 0 = id repetido, que é atualizado em vez de duplicado). A declaração morta `buscar` foi removida (só existia `buscar_por_id`).
4. **`guloso.c`:** ignora o destino de tipo `base` (a Terra não é destino) e usa o número real de candidatos. O comportamento para os demais destinos é idêntico ao da T1.
5. **Leitura de entrada:** `scanf` foi substituído por leitura de linha validada (entrada inválida não trava o programa).
6. **Interfaces da Trie e da Árvore B** foram alteradas com justificativa (seção 3.1).

### 2.4 Relação entre as funcionalidades antigas e as novas
- A **Hash** continua sendo a fonte única dos dados. **Trie** e **Árvore B** são índices secundários construídos a partir dela (`indexar()` em `main.c`).
- O **grafo** valida os extremos de cada rota consultando a Hash e usa `grafo_rotulo` para imprimir nomes.
- A **otimização (DP)** usa o **Dijkstra** para calcular o custo de combustível de cada destino (menor percurso a partir da Terra) e a Hash para os atributos. O guloso é rodado na mesma instância para comparação.
- As consultas da T1 (ID, nome, filtro, extremos, guloso) continuam no menu; a busca por nome agora mostra Trie × busca sequencial.

---

## 3. Estruturas de dados (Seção 9.2)

### 3.1 Interfaces e decisões de projeto
Os módulos da aplicação só enxergam os `.h`; as structs internas (`NoTrie`, `NoArvoreB`) são opacas.

| Estrutura | Interface da Parte 1 | Alteração na Parte 2 | Justificativa |
|---|---|---|---|
| Trie | `NoTrie* trie_criar()`, `Destino* trie_buscar_prefixo(NoTrie*, prefixo)` | `Trie*` (wrapper com raiz e contadores); `trie_buscar_prefixo` devolve **vários** resultados | a métrica "nós visitados" precisa de um dono; autocompletar retorna muitos nomes, não um só |
| Árvore B | `arvore_b_inserir(NoArvoreB* raiz, …)` | `ArvoreB*` (wrapper com raiz, `splits`, `altura`) | a raiz **muda** quando se divide; recebê-la por valor impediria a inserção |

### 3.2 Operações e complexidades
*n* = elementos; *m* = tamanho da palavra; *k* = resultados; *t* = grau mínimo da Árvore B.

| Estrutura | Operação | Complexidade |
|---|---|---|
| **Hash** | inserir | O(1) **amortizado** (pior caso O(n) no re-hashing) |
| | buscar por id | O(1) médio, O(n) pior caso |
| **Trie** | inserir / buscar exato | O(m) |
| | buscar por prefixo | O(m + nós da subárvore) |
| | espaço | O(nós · σ), σ = 128 |
| **Árvore B** | inserir / buscar | O(t · log_t n) |
| | mínimo / máximo | O(log_t n) |
| | listagem ordenada | O(n) |
| | faixa [a, b] | O(log n + k) (com poda de subárvores) |
| | altura | ≤ log_t((n+1)/2) |

### 3.3 Instrumentação (produzida pelas próprias estruturas)
- **Hash:** colisões (inserção em balde ocupado, **inclui** as ocorridas ao religar no re-hashing), fator de carga, nº de re-hashings, nós religados.
- **Trie:** nós visitados na última busca e acumulados (a raiz conta como 1; no autocompletar contam o caminho do prefixo e toda a subárvore percorrida).
- **Árvore B:** nº de splits e altura final (níveis; só a raiz = 1).

Saída real após carregar os 16 corpos (Hash iniciada com capacidade 8, Árvore B com t = 2):

```
Elementos: 16 | Capacidade: 32     Total de Colisoes: 11
Fator de Carga Atual: 0.50         Re-hashings: 2 | Nos religados: 18
Grau minimo t: 2 (de 1 a 3 chaves por no)   Operacoes de split: 6   Altura final: 3 nivel(is)
```

### 3.4 Análise de complexidade amortizada (re-hashing)
O pior caso O(n) de **uma** inserção ocorre quando o fator de carga ultrapassa 0,75 e todos os nós são religados em uma tabela de capacidade dobrada. Mas esse custo é raro e "pré-pago" pelas inserções anteriores.

**Método contábil.** Cobra-se 3 unidades por inserção: 1 paga a própria inserção e 2 ficam como crédito. Seja *m* a capacidade logo após um redimensionamento, com 0,375·*m* elementos (metade do limite). O próximo re-hashing ocorre quando há 0,75·*m* elementos, isto é, depois de 0,375·*m* novas inserções, e custa 0,75·*m* religações. Cada uma dessas 0,375·*m* inserções depositou 2 unidades, somando 0,75·*m*, exatamente o custo da religação. Logo o saldo nunca fica negativo e o custo amortizado por inserção é **3 = O(1)**.

**Evidência medida.** Nas 16 inserções houve 2 re-hashings e 18 nós religados (18 ≤ 2n = 32). O teste `teste_hash` insere 200 elementos a partir da capacidade 4 e verifica `realocacoes ≤ 2n`.

### 3.5 Testes das estruturas (`make test`)
- **Hash:** 200 inserções com vários re-hashings; todos os ids continuam encontráveis; fator de carga respeitado; id repetido não duplica.
- **Trie:** busca exata sem diferenciar caixa; "mars" visita exatamente 5 nós; prefixo vazio lista tudo; resultados em ordem alfabética.
- **Árvore B:** 500 chaves embaralhadas com t = 2, 3 e 5; `arvore_b_valida` confere ordenação, tamanho mínimo/máximo dos nós e folhas no mesmo nível; 3 chaves não geram split e a 4ª gera 1 split e altura 2; consulta por faixa visita menos nós que o percurso completo.

---

## 4. Otimização de recursos (Seção 9.3)

**Formulação: mochila 0/1 com dois recursos e grupos de exclusão mútua.**
- **Recursos e limites:** combustível (unidades de 10 Mkm) e equipamento (toneladas), informados pelo usuário.
- **Alternativas:** cada destino da Hash, exceto a base.
- **Custos:**
  - *Combustível* = custo do menor percurso (Dijkstra) da Terra até o destino na rede, arredondado para cima em unidades de 10 Mkm.
  - *Equipamento* = tonelagem por tipo de corpo: lua 10–15, planeta rochoso 40, gigante gasoso 80, anão 25 (definida pelo grupo, coluna `equipamento` do CSV).
- **Benefício:** raio médio (mesmo critério da T1).
- **Restrições:** orçamento de cada recurso + exclusão mútua: Fobos × Deimos (grupo 1, mesmo orbitador), Urano × Netuno (grupo 2, mesma janela de lançamento), Vanth × Kerberos (grupo 3, mesmo módulo de pouso).
- **Objetivo:** maximizar o benefício total.
- **Destinos inalcançáveis** a partir da base ficam fora da instância (aviso na tela).

**Solução (`otimizar_missao_dp`).** Os itens são organizados em *grupos* (item livre = grupo de 1 elemento). `dp[g][c][e]` = melhor benefício usando os `g` primeiros grupos com no máximo `c` de combustível e `e` de equipamento:

`dp[g][c][e] = max( dp[g-1][c][e],  max sobre i do grupo g de  dp[g-1][c-comb_i][e-equip_i] + benef_i )`

A tabela de decisões (1 byte por estado) permite reconstruir os destinos escolhidos voltando do último grupo ao primeiro.

**Complexidade.** Tempo O(n · Wc · We); memória O(g · Wc · We) (só duas camadas de valores; o restante é a tabela de decisões). É **pseudopolinomial**: cresce com os valores das capacidades, não com o tamanho da entrada (o problema geral é NP-difícil). Instâncias acima de 80 milhões de estados são recusadas com mensagem.

**Resultado e comparação com o guloso (instância real, 15 candidatos).**

| Cenário (comb, equip) | DP | Guloso |
|---|---|---|
| (40, 30) | 1748,1 | 1748,1 |
| (150, 100) | 71648,0 | 71648,0 |
| (300, 150) | 77710,9 | 77710,9 |
| **(600, 250)** | **153516,1** | **136419,1** (−11,1%) |
| (1100, 400) | 167598,9 | 167598,9 |

No cenário (600, 250) o guloso gasta 80 t com Vênus, Lua e Ceres (alta razão benefício/custo) e deixa de levar Urano; a DP abre mão desses itens e escolhe Júpiter + Saturno + Urano + Fobos. Nos testes automáticos a DP coincidiu com a **força bruta** em 400 instâncias aleatórias, e o guloso foi estritamente pior em 86 delas.

**Limitações:** custos discretizados (arredondamento para cima); exclusões modeladas apenas como grupos "no máximo um" (não há dependências do tipo "só vai a B se for a A"); no máximo 64 destinos.

---

## 5. Redes e planejamento (Seção 9.4)

### 5.1 Modelagem
- **Vértices:** os 16 corpos (mesmo `id` da Hash). **Arestas:** enlaces de transporte/comunicação, dirigidos; `bidirecional = 1` gera duas arestas. A rede é lida de `rotas.csv`; o **enlace Plutão → Éris é só de ida** (não há infraestrutura de retorno).
- **Custo da aresta** (Mkm equivalentes) = |Δ distância orbital| + **taxa fixa de escala de 30** (frenagem/inserção orbital). Entre planetas usa-se a diferença dos semieixos ao Sol; entre corpo e lua, a distância da lua ao corpo. A taxa faz com que menos escalas compense.
- **Capacidade** (toneladas por janela) = `min(1000, round(2000 / (1 + custo/50)))`: decresce com a distância.
- Os valores foram definidos pelo grupo (permitido pelo enunciado) e estão gravados no CSV.

### 5.2 Funcionalidades

| Seção | Funcionalidade | Algoritmo | Complexidade |
|---|---|---|---|
| 5.1 | Menor percurso, com tratamento de "sem caminho" | **Dijkstra** com heap binária | O((V+E) log V) |
| 5.2 | Sequência válida de atividades e detecção de dependência circular | **Ordenação topológica (Kahn)** + DFS para exibir o ciclo | O(V+E) |
| 5.3 | Conexões de menor custo (floresta se desconexa) | **Kruskal** + union-find | O(E log E) |
| 5.4 | Fluxo máximo e gargalos (corte mínimo) | **Edmonds-Karp** (matriz de resíduos) | O(V³E) |
| 5.5 | Ciclos e estrutura da rede | DFS com 3 cores; contagem de componentes, densidade, hub, nº ciclomático | O(V²) |

Como a análise contribui para a missão: o **número de ciclos independentes** (ligações − vértices + componentes) mede as rotas alternativas, e 0 significaria uma rede em árvore em que qualquer falha isola uma parte; o **hub** (maior grau) indica a melhor base logística; o **ciclo dirigido** indica onde há caminho de ida e volta.

### 5.3 Resultados (rede real)
- **Terra → Plutão:** Terra → Marte → Júpiter → Urano → Netuno → Plutão, custo **5906,842** (5 escalas). **Terra → Éris:** 10210,524. **Éris → Terra:** *não existe percurso* (rota só de ida).
- **Kruskal:** 15 ligações, custo total **10758,750** (descarta 4 enlaces redundantes que fechariam ciclos).
- **Fluxo Terra → Plutão:** **59 t/janela**; o gargalo único é Urano → Netuno (capacidade 59). Capacidade do corte = fluxo máximo, como manda o teorema.
- **Análise:** 19 ligações, 1 componente, 4 ciclos independentes, hub = Marte (5 ligações).
- **Atividades:** `atividades.csv` gera uma ordem válida de 11 etapas; `atividades_ciclo.csv` é rejeitada, exibindo o ciclo `construir_foguete → … → retorno_terra → construir_foguete`.

---

## 6. Funcionalidade adicional: Opção A, Kosaraju (Seção 9.5)

- **Problema:** achar conjuntos de corpos que se alcançam mutuamente na rede dirigida (grupos fortemente conectados).
- **Modelagem:** usa o mesmo grafo dirigido da rede. O grafo transposto é construído por `grafo_transposto`.
- **Solução:** (1) DFS no grafo original empilhando os vértices pelo tempo de término; (2) DFS no transposto, na ordem inversa de término; cada árvore da 2ª DFS é um grupo. Os grupos saem numerados em **ordem topológica** do grafo condensado, e o programa lista os grupos, as relações entre eles e classifica cada um como *origem*, *sumidouro* ou *isolado*.
- **Complexidade:** as duas DFS custam O(V+E). Construir o transposto custa O(E·grau) porque as arestas são inseridas no fim da lista (irrelevante com V ≤ 64).
- **Exemplos de execução:**
  - `rotas.csv` → **2 grupos**: 15 corpos mutuamente alcançáveis + {Éris} como *sumidouro* (dá para chegar, não há volta). Relação: Grupo 0 → Grupo 1.
  - `rotas_conexa.csv` → **1 grupo** com os 16 corpos ("a rede é fortemente conexa").
  - Os testes cobrem também: grafo com 4 grupos, anel, cadeia (DAG, cada vértice é um grupo), vértices isolados e grafo vazio.
- **Significado para a missão:** o grupo sumidouro mostra destinos de **missão só de ida**; o grupo de origem mostra de onde partem as rotas.
- **Limitações:** considera só a existência de rota (não os custos); recursivo (profundidade ≤ V ≤ 64).

---

## 7. Integração e testes (Seção 9.6)

`make test` (ou `testar.bat`) executa **132 verificações** (todas passando; sem erros de memória sob AddressSanitizer/UBSan):

| Grupo | O que é verificado |
|---|---|
| Hash, Trie, Árvore B | seção 3.5 |
| Dijkstra | exemplo clássico (custo 20, caminho 0-2-5-4); grafo dirigido; origem = destino; índices inválidos; vértice isolado; aresta negativa rejeitada; custo zero |
| Topológica | toda dependência respeitada; ciclo detectado e conferido aresta a aresta; autoaresta; grafo vazio |
| Kruskal | custo 14 no exemplo clássico; floresta em grafo desconexo; grafo vazio / 1 vértice |
| Fluxo máximo | 23 no exemplo clássico (CLRS); corte = fluxo; fluxo reverso 0; origem = destino inválido; arestas paralelas |
| Kosaraju | 4 grupos; ordem topológica dos grupos; anel; cadeia; sem arestas; vazio |
| **DP** | **= força bruta em 400 instâncias aleatórias**; solução sempre viável; guloso nunca supera a DP; capacidade 0; entradas inválidas; instância gigante recusada |
| Integração | todos os números da seção 5.3 e da tabela da seção 4 sobre os CSV reais; arquivo inexistente; linhas inválidas em CSV; se a pasta `dados/` não for encontrada, falha com mensagem clara em vez de travar |

**Casos de uso pelo menu:** opção 9 → `600` e `250`; opção 10 (cenários); 11 → `terre` / `eris` e depois o inverso; 14 → `terre` / `pluton`; 17 → `dados/rotas_conexa.csv` e depois 16; 18 → `dados/atividades_ciclo.csv` e depois 12.

### Limitações conhecidas e possíveis extensões
- DP pseudopolinomial; no máximo 64 destinos e 64 vértices (constantes `MAX_ITENS` e `MAX_V`).
- Não há remoção na Trie nem na Árvore B (não exigida); a Trie aceita apenas ASCII.
- O custo das rotas é um modelo simplificado (distância + taxa de escala), não uma trajetória de Hohmann real.
- Extensões: cronograma com durações (caminho crítico), A* sobre a rede, dependências "A exige B" na DP.

---

## 8. Parte 1: Estrutura Base e Estratégia Gulosa (Consolidado)

A base do sistema foi construída na primeira etapa utilizando uma **Tabela Hash** com encadeamento separado (função *djb2*), instrumentada para rastrear em tempo real o número exato de colisões e o fator de carga, além de operações de consulta direta por ID, pesquisa por nome, filtragem por benefício mínimo e relatório de extremos logísticos[cite: 12, 13].

Para o planejamento inicial de missões, implementou-se um **Algoritmo Guloso (Opção A)** que recebe um limite de recursos (orçamento/combustível) e ordena os destinos de forma decrescente pela razão de eficiência:

$$\text{Razão} = \frac{\text{Benefício}}{\text{Custo}} = \frac{\text{Raio Médio}}{\text{Distância Orbital}}$$

* **Raio Médio (`meanRadius` — Benefício):** Quanto maior o corpo celeste, maior é a sua área de superfície disponível para exploração científica e maior a probabilidade de concentrar recursos minerais e geológicos de alto valor para a agência.
* **Distância Orbital (`semimajorAxis` — Custo):** Representa o raio médio da órbita. Quanto maior essa distância, maior o percurso necessário, exigindo maior tempo de trânsito, consumo de combustível/propulsão e elevando o custo logístico da operação[cite: 12].

**Limitação da Estratégia Gulosa:** Por adotar uma escolha estritamente local ("Greedy Choice") em um problema discreto (*Mochila 0/1*), o algoritmo pode falhar em atingir o ótimo global. Quando o orçamento residual após escolher um destino muito eficiente (porém pequeno) não basta para incluir um alvo massivo de alto retorno (como Júpiter ou Urano), o algoritmo preenche o restante do orçamento com destinos menores de baixo rendimento. É exatamente essa limitação combinatória que a **Programação Dinâmica da Parte 2** (Seção 4) supera.

