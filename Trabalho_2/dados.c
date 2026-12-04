#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "dados.h"
#include "util.h"

static int converter_real(const char* s, double* out) {
    if (s[0] == '\0') return 0;
    char* fim;
    *out = strtod(s, &fim);
    return *fim == '\0';
}

static int converter_inteiro(const char* s, int* out) {
    if (s[0] == '\0') return 0;
    char* fim;
    long v = strtol(s, &fim, 10);
    if (*fim != '\0') return 0;
    *out = (int)v;
    return 1;
}

int carregar_dados_csv(TabelaHash* th, const char* arquivo) {
    FILE* f = fopen(arquivo, "r");
    if (f == NULL) {
        printf("Erro: Nao foi possivel abrir o arquivo %s!\n", arquivo);
        return -1;
    }

    char linha[512];
    int carregados = 0, ignoradas = 0, numero_linha = 1;

    // Pula a primeira linha (cabecalho)
    if (fgets(linha, sizeof(linha), f) == NULL) { fclose(f); return 0; }

    while (fgets(linha, sizeof(linha), f) != NULL) {
        numero_linha++;
        char* campos[7];
        int nc = dividir_csv(linha, campos, 7);
        if (nc == 1 && campos[0][0] == '\0') continue;      // linha em branco

        Destino d;
        memset(&d, 0, sizeof d);
        strcpy(d.tipo, "desconhecido");

        int ok = (nc >= 4) && campos[0][0] != '\0' && campos[1][0] != '\0'
              && converter_real(campos[2], &d.custo)
              && converter_real(campos[3], &d.beneficio)
              && d.custo > 0 && d.beneficio >= 0;
        if (ok && nc >= 5 && campos[4][0] != '\0') {
            strncpy(d.tipo, campos[4], sizeof(d.tipo) - 1);
        }
        if (ok && nc >= 6 && campos[5][0] != '\0')
            ok = converter_inteiro(campos[5], &d.equipamento) && d.equipamento >= 0;
        if (ok && nc >= 7 && campos[6][0] != '\0')
            ok = converter_inteiro(campos[6], &d.grupo) && d.grupo >= 0;

        if (!ok) {
            printf("Aviso: linha %d de %s ignorada (formato invalido).\n", numero_linha, arquivo);
            ignoradas++;
            continue;
        }
        strncpy(d.id, campos[0], sizeof(d.id) - 1);
        strncpy(d.nome, campos[1], sizeof(d.nome) - 1);

        inserir(th, d);
        carregados++;
    }

    fclose(f);
    printf("Dados do arquivo %s carregados na Tabela Hash: %d destinos", arquivo, carregados);
    if (ignoradas > 0) printf(" (%d linhas ignoradas)", ignoradas);
    printf(".\n");
    return carregados;
}
