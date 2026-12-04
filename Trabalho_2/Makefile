CC      = gcc
CFLAGS  = -std=c99 -Wall -Wextra -pedantic -O2 -I.
MODULOS = util.c hash.c dados.c trie.c arvore_b.c consultas.c guloso.c grafo.c redes.c scc.c otimizacao.c

all: trabalho

trabalho: main.c $(MODULOS)
	$(CC) $(CFLAGS) -o trabalho main.c $(MODULOS)

testes: tests/testes.c $(MODULOS)
	$(CC) $(CFLAGS) -o testes tests/testes.c $(MODULOS)

test: testes
	./testes

clean:
	rm -f trabalho testes trabalho.exe testes.exe
