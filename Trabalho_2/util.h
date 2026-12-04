#ifndef UTIL_H
#define UTIL_H
#include <stddef.h>

// Funcoes auxiliares de texto e de leitura segura do teclado.

// Divide uma linha CSV em campos (modifica a linha). Mantem campos vazios,
// remove espacos/\r\n das pontas e devolve a quantidade de campos.
int dividir_csv(char* linha, char* campos[], int max_campos);

// Remove espacos das duas pontas (devolve ponteiro dentro da propria string).
char* aparar(char* s);

// Le uma linha do teclado (sem o \n). Devolve 0 em EOF.
int ler_linha(const char* prompt, char* buf, size_t tam);

// Leitura validada: devolvem 1 se o usuario digitou um numero valido.
int ler_inteiro(const char* prompt, int* valor);
int ler_real(const char* prompt, double* valor);

// Procura a pasta de dados (a que contem corposCelestes.csv) a partir da pasta atual.
// 'preferida' (pode ser NULL) e tentada primeiro. Devolve o caminho ou NULL.
const char* localizar_pasta_dados(const char* preferida);

#endif
