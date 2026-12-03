# Atividade: grafos e localização de municípios

Programas em C que usam a biblioteca IBGE do repositório. Rode os comandos a partir da raiz do projeto, em Linux (ou WSL).

Questões 1, 2, 3, 5, 6 e 7 (usam a biblioteca e precisam de internet):

    gcc -std=c11 -Wall -Wextra -Wpedantic -Iinclude atividade/qN.c -Llib -libge -lm -Wl,-rpath,'$ORIGIN/../lib' -o atividade/qN
    ./atividade/qN

Troque `N` pelo número da questão. A questão 7 salva as coordenadas em `atividade/municipios_cache.csv` e pode ser executada de novo para continuar de onde parou.

Questão 8 (usa a tabela do enunciado, não precisa de internet):

    gcc -std=c11 -Wall -Wextra -Wpedantic atividade/q8.c -o atividade/q8 -lm
    ./atividade/q8

Os resultados estão nos arquivos `atividade/resultado_qN.txt` e o mapa da questão 8 em `atividade/mapa_q8.svg`.
