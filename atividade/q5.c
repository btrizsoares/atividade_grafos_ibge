#include <stdio.h>
#include <math.h>
#include "ibge_api.h"

#define PI 3.14159265358979323846
#define RAIO_TERRA 6371.0
#define COD_PAU_DOS_FERROS 2409407
#define COD_NATAL 2408102
#define LIMITE_KM 20.0
#define MAX_MUN 200

typedef struct {
    int codigos[MAX_MUN];
    int total;
} Lista;

static Municipio mun[MAX_MUN];
static double matriz[MAX_MUN][MAX_MUN];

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

static int indice_do_codigo(int codigo, int n) {
    for (int i = 0; i < n; i++) {
        if (mun[i].codigo == codigo) return i;
    }
    return -1;
}

int main(void) {
    Lista lista;
    IbgeStatus status;
    int n = 0;

    lista.total = 0;

    fprintf(stderr, "Listando municipios...\n");
    status = ibgeListarMunicipios(coletar, &lista);
    if (status != IBGE_OK) {
        fprintf(stderr, "Erro ao listar municipios: %s\n", ibgeStatusMensagem(status));
        return 1;
    }
    fprintf(stderr, "%d municipios do RN encontrados.\n", lista.total);

    for (int i = 0; i < lista.total; i++) {
        fprintf(stderr, "\rConsultando %d/%d...", i + 1, lista.total);
        fflush(stderr);
        status = ibgeBuscarMunicipio(lista.codigos[i], &mun[n]);
        if (status != IBGE_OK) {
            fprintf(stderr, "\nAviso: falha no codigo %d (%s)\n",
                    lista.codigos[i], ibgeStatusMensagem(status));
            continue;
        }
        n++;
    }
    fprintf(stderr, "\n");

    int arestas = 0;
    for (int i = 0; i < n; i++) {
        for (int j = i + 1; j < n; j++) {
            double d = haversine(mun[i].latitude, mun[i].longitude,
                                 mun[j].latitude, mun[j].longitude);
            if (d <= LIMITE_KM) {
                matriz[i][j] = d;
                matriz[j][i] = d;
                arestas++;
            }
        }
    }
    printf("Grafo: %d vertices, %d arestas (limite de %.0f km)\n", n, arestas, LIMITE_KM);

    int origem = indice_do_codigo(COD_PAU_DOS_FERROS, n);
    int destino = indice_do_codigo(COD_NATAL, n);
    if (origem < 0 || destino < 0) {
        fprintf(stderr, "Pau dos Ferros ou Natal nao encontrados.\n");
        return 1;
    }

    int fila[MAX_MUN], ini = 0, fim = 0;
    int visitado[MAX_MUN] = {0};
    int pai[MAX_MUN];
    for (int i = 0; i < n; i++) pai[i] = -1;

    fila[fim++] = origem;
    visitado[origem] = 1;
    while (ini < fim) {
        int u = fila[ini++];
        for (int v = 0; v < n; v++) {
            if (matriz[u][v] > 0 && !visitado[v]) {
                visitado[v] = 1;
                pai[v] = u;
                fila[fim++] = v;
            }
        }
    }
    printf("A busca a partir de %s alcancou %d municipios.\n", mun[origem].nome, fim);

    if (!visitado[destino]) {
        printf("NAO existe rota de %s ate %s com saltos de ate %.0f km.\n",
               mun[origem].nome, mun[destino].nome, LIMITE_KM);
        return 0;
    }

    int caminho[MAX_MUN], tam = 0;
    for (int v = destino; v != -1; v = pai[v]) caminho[tam++] = v;

    printf("Rota encontrada com %d saltos:\n", tam - 1);
    double total = 0.0;
    for (int k = tam - 1; k >= 0; k--) {
        int v = caminho[k];
        if (k < tam - 1) {
            double trecho = matriz[caminho[k + 1]][v];
            total += trecho;
            printf("   -> %s (%.2f km)\n", mun[v].nome, trecho);
        } else {
            printf("   %s (partida)\n", mun[v].nome);
        }
    }
    printf("Distancia total da rota: %.2f km\n", total);
    return 0;
}
