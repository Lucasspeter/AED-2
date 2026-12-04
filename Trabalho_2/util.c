#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <limits.h>
#include "util.h"

char* aparar(char* s) {
    while (isspace((unsigned char)*s)) s++;
    size_t n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) s[--n] = '\0';
    return s;
}

int dividir_csv(char* linha, char* campos[], int max_campos) {
    int n = 0;
    char* p = linha;
    while (n < max_campos) {
        campos[n++] = p;
        char* virgula = strchr(p, ',');
        if (virgula == NULL) break;
        *virgula = '\0';
        p = virgula + 1;
    }
    for (int i = 0; i < n; i++) campos[i] = aparar(campos[i]);
    return n;
}

int ler_linha(const char* prompt, char* buf, size_t tam) {
    if (prompt) { printf("%s", prompt); fflush(stdout); }
    if (fgets(buf, (int)tam, stdin) == NULL) return 0;
    size_t n = strlen(buf);
    if (n > 0 && buf[n - 1] == '\n') {
        buf[n - 1] = '\0';
    } else {
        int c; // linha maior que o buffer: descarta o resto
        while ((c = getchar()) != '\n' && c != EOF);
    }
    char* t = aparar(buf);
    if (t != buf) memmove(buf, t, strlen(t) + 1);
    return 1;
}

int ler_inteiro(const char* prompt, int* valor) {
    char buf[64];
    if (!ler_linha(prompt, buf, sizeof buf) || buf[0] == '\0') return 0;
    char* fim;
    long v = strtol(buf, &fim, 10);
    if (*fim != '\0' || v < INT_MIN || v > INT_MAX) return 0;
    *valor = (int)v;
    return 1;
}

int ler_real(const char* prompt, double* valor) {
    char buf[64];
    if (!ler_linha(prompt, buf, sizeof buf) || buf[0] == '\0') return 0;
    for (char* p = buf; *p; p++) if (*p == ',') *p = '.'; // aceita 1,5
    char* fim;
    double v = strtod(buf, &fim);
    if (*fim != '\0') return 0;
    *valor = v;
    return 1;
}

const char* localizar_pasta_dados(const char* preferida) {
    static char achada[300];
    const char* candidatas[] = { NULL, "dados", "Trabalho_2/dados", "../dados",
                                 "../Trabalho_2/dados", "../../Trabalho_2/dados" };
    candidatas[0] = preferida;
    for (size_t i = 0; i < sizeof candidatas / sizeof candidatas[0]; i++) {
        if (candidatas[i] == NULL || candidatas[i][0] == '\0') continue;
        char arq[400];
        snprintf(arq, sizeof arq, "%s/corposCelestes.csv", candidatas[i]);
        FILE* f = fopen(arq, "r");
        if (f != NULL) {
            fclose(f);
            snprintf(achada, sizeof achada, "%s", candidatas[i]);
            return achada;
        }
    }
    return NULL;
}
