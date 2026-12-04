#ifndef DADOS_H
#define DADOS_H

#include "hash.h"

// Le o CSV (id,nome,custo,beneficio[,tipo,equipamento,grupo]) e insere na Hash.
// Devolve quantos destinos foram carregados, ou -1 se o arquivo nao abriu.
// Linhas invalidas sao ignoradas com aviso.
int carregar_dados_csv(TabelaHash* th, const char* nome_arquivo);

#endif
