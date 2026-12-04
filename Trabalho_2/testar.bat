@echo off
rem Compila e executa os testes. Pode ser executado de qualquer pasta.
cd /d "%~dp0"
gcc -std=c99 -Wall -Wextra -I. -o testes.exe tests\testes.c util.c hash.c dados.c trie.c arvore_b.c consultas.c guloso.c grafo.c redes.c scc.c otimizacao.c
if errorlevel 1 ( echo. & echo ERRO de compilacao. & pause & exit /b 1 )
testes.exe
pause
