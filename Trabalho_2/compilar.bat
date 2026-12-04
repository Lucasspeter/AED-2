@echo off
rem Compila o programa. Pode ser executado de qualquer pasta (duplo clique ou terminal).
cd /d "%~dp0"
gcc -std=c99 -Wall -Wextra -I. -o trabalho.exe main.c util.c hash.c dados.c trie.c arvore_b.c consultas.c guloso.c grafo.c redes.c scc.c otimizacao.c
if errorlevel 1 ( echo. & echo ERRO de compilacao. & pause & exit /b 1 )
echo Compilado: trabalho.exe  ^(execute: trabalho.exe^)
