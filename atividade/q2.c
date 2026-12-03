#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "ibge_api.h"

#define PI 3.14159265358979323846
#define RAIO_TERRA 6371.0
#define COD_PAU_DOS_FERROS 2409407
#define MAX_MUN 700

typedef struct {
    int codigos[MAX_MUN];
    int total;
} Lista;

typedef struct {
    char nome[IBGE_NOME_TAMANHO];
    char uf[IBGE_SIGLA_UF_TAMANHO];
    int codigo;
    double dist;
} Resultado;

double haversine(double lat1, double lon1, double lat2, double lon2) {
    double phi1 = lat1 * PI / 180.0;
    double phi2 = lat2 * PI / 180.0;
    double dphi = phi2 - phi1;
    double dlambda = (lon2 - lon1) * PI / 180.0;
    double a = sin(dphi / 2) * sin(dphi / 2)
             + cos(phi1) * cos(phi2) * sin(dlambda / 2) * sin(dlambda / 2);
    double c = 2.0 * atan2(sqrt(a), sqrt(1.0 - a));
    return RAIO_TERRA * c;
}

static int coletar(int codigo, const char *nome, void *contexto) {
    (void)nome;
    Lista *lista = (Lista *)contexto;
    int uf = codigo / 100000;
    if (uf == 23 || uf == 24 || uf == 25) {
        if (lista->total >= MAX_MUN) return 0;
        lista->codigos[lista->total++] = codigo;
    }
    return 1;
}

static int comparar(const void *a, const void *b) {
    const Resultado *ra = (const Resultado *)a;
    const Resultado *rb = (const Resultado *)b;
    if (ra->dist < rb->dist) return -1;
    if (ra->dist > rb->dist) return 1;
    return 0;
}

int main(void) {
    Municipio origem;
    Lista lista;
    Resultado resultados[MAX_MUN];
    int n = 0;
    IbgeStatus status;

    lista.total = 0;

    status = ibgeBuscarMunicipio(COD_PAU_DOS_FERROS, &origem);
    if (status != IBGE_OK) {
        fprintf(stderr, "Erro ao buscar Pau dos Ferros: %s\n", ibgeStatusMensagem(status));
        return 1;
    }

    fprintf(stderr, "Listando municipios...\n");
    status = ibgeListarMunicipios(coletar, &lista);
    if (status != IBGE_OK) {
        fprintf(stderr, "Erro ao listar municipios: %s\n", ibgeStatusMensagem(status));
        return 1;
    }
    fprintf(stderr, "%d municipios de CE, RN e PB encontrados.\n", lista.total);

    for (int i = 0; i < lista.total; i++) {
        if (lista.codigos[i] == COD_PAU_DOS_FERROS) continue;

        Municipio m;
        fprintf(stderr, "\rConsultando %d/%d...", i + 1, lista.total);
        fflush(stderr);

        status = ibgeBuscarMunicipio(lista.codigos[i], &m);
        if (status != IBGE_OK) {
            fprintf(stderr, "\nAviso: falha no codigo %d (%s)\n",
                    lista.codigos[i], ibgeStatusMensagem(status));
            continue;
        }

        snprintf(resultados[n].nome, sizeof(resultados[n].nome), "%s", m.nome);
        snprintf(resultados[n].uf, sizeof(resultados[n].uf), "%s", m.uf);
        resultados[n].codigo = m.codigo;
        resultados[n].dist = haversine(origem.latitude, origem.longitude,
                                       m.latitude, m.longitude);
        n++;
    }
    fprintf(stderr, "\n");

    qsort(resultados, n, sizeof(Resultado), comparar);

    printf("10 municipios mais proximos de %s (%s):\n", origem.nome, origem.uf);
    for (int i = 0; i < 10 && i < n; i++) {
        printf("%2d. %-28s %s  codigo %d  %.2f km\n",
               i + 1, resultados[i].nome, resultados[i].uf,
               resultados[i].codigo, resultados[i].dist);
    }
    return 0;
}
