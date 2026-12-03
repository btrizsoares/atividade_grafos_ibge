#include <stdio.h>
#include <math.h>
#include "ibge_api.h"

#define PI 3.14159265358979323846
#define RAIO_TERRA 6371.0
#define COD_PAU_DOS_FERROS 2409407
#define COD_MOSSORO 2408003
#define LIMITE_KM 100.0
#define MAX_MUN 300

typedef struct {
    int codigos[MAX_MUN];
    int total;
} Lista;

typedef struct {
    char nome[IBGE_NOME_TAMANHO];
    int codigo;
    double dist_pdf;
    double dist_mossoro;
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
    if (codigo / 100000 == 24) {
        if (lista->total >= MAX_MUN) return 0;
        lista->codigos[lista->total++] = codigo;
    }
    return 1;
}

int main(void) {
    Municipio pdf, mossoro;
    Lista lista;
    Resultado resultados[MAX_MUN];
    int n = 0;
    IbgeStatus status;

    lista.total = 0;

    status = ibgeBuscarMunicipio(COD_PAU_DOS_FERROS, &pdf);
    if (status != IBGE_OK) {
        fprintf(stderr, "Erro ao buscar Pau dos Ferros: %s\n", ibgeStatusMensagem(status));
        return 1;
    }
    status = ibgeBuscarMunicipio(COD_MOSSORO, &mossoro);
    if (status != IBGE_OK) {
        fprintf(stderr, "Erro ao buscar Mossoro: %s\n", ibgeStatusMensagem(status));
        return 1;
    }

    fprintf(stderr, "Listando municipios...\n");
    status = ibgeListarMunicipios(coletar, &lista);
    if (status != IBGE_OK) {
        fprintf(stderr, "Erro ao listar municipios: %s\n", ibgeStatusMensagem(status));
        return 1;
    }
    fprintf(stderr, "%d municipios do RN encontrados.\n", lista.total);

    for (int i = 0; i < lista.total; i++) {
        Municipio m;
        fprintf(stderr, "\rConsultando %d/%d...", i + 1, lista.total);
        fflush(stderr);

        status = ibgeBuscarMunicipio(lista.codigos[i], &m);
        if (status != IBGE_OK) {
            fprintf(stderr, "\nAviso: falha no codigo %d (%s)\n",
                    lista.codigos[i], ibgeStatusMensagem(status));
            continue;
        }

        double d1 = haversine(pdf.latitude, pdf.longitude, m.latitude, m.longitude);
        double d2 = haversine(mossoro.latitude, mossoro.longitude, m.latitude, m.longitude);

        if (d1 <= LIMITE_KM && d2 <= LIMITE_KM) {
            snprintf(resultados[n].nome, sizeof(resultados[n].nome), "%s", m.nome);
            resultados[n].codigo = m.codigo;
            resultados[n].dist_pdf = d1;
            resultados[n].dist_mossoro = d2;
            n++;
        }
    }
    fprintf(stderr, "\n");

    printf("Municipios do RN a ate %.0f km de %s e de %s:\n",
           LIMITE_KM, pdf.nome, mossoro.nome);
    for (int i = 0; i < n; i++) {
        printf("%3d. %-28s codigo %d | Pau dos Ferros: %6.2f km | Mossoro: %6.2f km\n",
               i + 1, resultados[i].nome, resultados[i].codigo,
               resultados[i].dist_pdf, resultados[i].dist_mossoro);
    }
    printf("Total: %d municipios\n", n);
    return 0;
}
