#include <stdio.h>
#include <string.h>
#include <math.h>
#include "ibge_api.h"

#define PI 3.14159265358979323846
#define RAIO_TERRA 6371.0
#define LIMITE_KM 15.0
#define MAX_MUN 6000
#define ARQ_CACHE "atividade/municipios_cache.csv"

typedef struct {
    int codigo;
    char nome[IBGE_NOME_TAMANHO];
    char uf[IBGE_SIGLA_UF_TAMANHO];
    double lat;
    double lon;
} Cidade;

typedef struct {
    int codigos[MAX_MUN];
    int total;
} Lista;

static Cidade cache[MAX_MUN];
static Cidade cidades[MAX_MUN];
static Lista lista;
static int grau[MAX_MUN];
static int outra[MAX_MUN];

static const char *ufs[27] = {
    "AC", "AL", "AM", "AP", "BA", "CE", "DF", "ES", "GO", "MA", "MG", "MS", "MT", "PA",
    "PB", "PE", "PI", "PR", "RJ", "RN", "RO", "RR", "RS", "SC", "SE", "SP", "TO"
};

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
    Lista *l = (Lista *)contexto;
    if (l->total >= MAX_MUN) return 0;
    l->codigos[l->total++] = codigo;
    return 1;
}

static int carregar_cache(void) {
    FILE *f = fopen(ARQ_CACHE, "r");
    if (!f) return 0;
    int n = 0;
    char linha[300];
    while (n < MAX_MUN && fgets(linha, sizeof(linha), f)) {
        Cidade c;
        if (sscanf(linha, "%d;%2[^;];%lf;%lf;%127[^\n]",
                   &c.codigo, c.uf, &c.lat, &c.lon, c.nome) == 5) {
            cache[n++] = c;
        }
    }
    fclose(f);
    return n;
}

static int procurar(int codigo, int n) {
    for (int i = 0; i < n; i++) {
        if (cache[i].codigo == codigo) return i;
    }
    return -1;
}

int main(void) {
    IbgeStatus status;
    int ncache = carregar_cache();
    fprintf(stderr, "%d municipios ja estavam no arquivo de cache.\n", ncache);

    fprintf(stderr, "Listando municipios do Brasil...\n");
    status = ibgeListarMunicipios(coletar, &lista);
    if (status != IBGE_OK) {
        fprintf(stderr, "Erro ao listar municipios: %s\n", ibgeStatusMensagem(status));
        return 1;
    }
    fprintf(stderr, "%d municipios encontrados.\n", lista.total);

    FILE *arq = fopen(ARQ_CACHE, "a");
    if (!arq) {
        fprintf(stderr, "Nao foi possivel abrir %s\n", ARQ_CACHE);
        return 1;
    }

    int n = 0, falhas = 0;
    for (int i = 0; i < lista.total; i++) {
        int idx = procurar(lista.codigos[i], ncache);
        if (idx >= 0) {
            cidades[n++] = cache[idx];
            continue;
        }

        Municipio m;
        fprintf(stderr, "\rConsultando %d/%d...", i + 1, lista.total);
        fflush(stderr);
        status = ibgeBuscarMunicipio(lista.codigos[i], &m);
        if (status != IBGE_OK) {
            fprintf(stderr, "\nAviso: falha no codigo %d (%s)\n",
                    lista.codigos[i], ibgeStatusMensagem(status));
            falhas++;
            continue;
        }

        Cidade c;
        c.codigo = m.codigo;
        snprintf(c.nome, sizeof(c.nome), "%s", m.nome);
        snprintf(c.uf, sizeof(c.uf), "%s", m.uf);
        c.lat = m.latitude;
        c.lon = m.longitude;

        fprintf(arq, "%d;%s;%.6f;%.6f;%s\n", c.codigo, c.uf, c.lat, c.lon, c.nome);
        fflush(arq);
        cidades[n++] = c;
    }
    fclose(arq);
    fprintf(stderr, "\n");

        if (falhas > 0) {
        fprintf(stderr, "ATENCAO: %d municipio(s) ficaram de fora por falha da API.\n", falhas);
    }

    long arestas = 0;
    for (int i = 0; i < n; i++) {
        for (int j = i + 1; j < n; j++) {
            double d = haversine(cidades[i].lat, cidades[i].lon,
                                 cidades[j].lat, cidades[j].lon);
            if (d <= LIMITE_KM) {
                arestas++;
                grau[i]++;
                grau[j]++;
                if (strcmp(cidades[i].uf, cidades[j].uf) != 0) {
                    outra[i]++;
                    outra[j]++;
                }
            }
        }
    }
    printf("Grafo: %d vertices, %ld arestas (limite de %.0f km)\n\n", n, arestas, LIMITE_KM);
        printf("Observacao: %d municipio(s) ficaram de fora por falha da API do IBGE.\n\n", falhas);

    printf("UF | Municipio | Codigo IBGE | Vizinhos (de outra UF)\n");
    for (int u = 0; u < 27; u++) {
        int maximo = -1;
        for (int i = 0; i < n; i++) {
            if (strcmp(cidades[i].uf, ufs[u]) == 0 && grau[i] > maximo) {
                maximo = grau[i];
            }
        }
        if (maximo < 0) continue;

        for (int i = 0; i < n; i++) {
            if (strcmp(cidades[i].uf, ufs[u]) == 0 && grau[i] == maximo) {
                printf("%s | %s | %d | %d vizinhos (%d de outra UF)\n",
                       ufs[u], cidades[i].nome, cidades[i].codigo, grau[i], outra[i]);
            }
        }
    }
    return 0;
}
