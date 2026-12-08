#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "ibge_api.h"

#define PI 3.14159265358979323846
#define RAIO_TERRA 6371.0
#define INF 1e18
#define MAX_MUN 6000
#define MAX_GRAFO 700
#define N_TSP 19
#define ARQ_CACHE "atividade/municipios_cache.csv"
#define ARQ_MAPA "atividade/mapa_q8.svg"

#define COD_PAU_DOS_FERROS 2409407
#define COD_MOSSORO 2408003
#define COD_NATAL 2408102
#define COD_JOAO_PESSOA 2507507

#define UF_CE 23
#define UF_RN 24
#define UF_PB 25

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

typedef struct {
    int indice;
    double dist;
} Proximidade;

static Cidade cidades[MAX_MUN];
static int total_cidades = 0;
static Lista lista;
static double matriz[MAX_GRAFO][MAX_GRAFO];

static double haversine(double lat1, double lon1, double lat2, double lon2) {
    double phi1 = lat1 * PI / 180.0;
    double phi2 = lat2 * PI / 180.0;
    double dphi = phi2 - phi1;
    double dlambda = (lon2 - lon1) * PI / 180.0;
    double a = sin(dphi / 2) * sin(dphi / 2)
             + cos(phi1) * cos(phi2) * sin(dlambda / 2) * sin(dlambda / 2);
    double c = 2.0 * atan2(sqrt(a), sqrt(1.0 - a));
    return RAIO_TERRA * c;
}

static double distancia(const Cidade *a, const Cidade *b) {
    return haversine(a->lat, a->lon, b->lat, b->lon);
}

static int procurar(int codigo) {
    for (int i = 0; i < total_cidades; i++) {
        if (cidades[i].codigo == codigo) return i;
    }
    return -1;
}

static Cidade converter(const Municipio *m) {
    Cidade c;
    c.codigo = m->codigo;
    snprintf(c.nome, sizeof(c.nome), "%s", m->nome);
    snprintf(c.uf, sizeof(c.uf), "%s", m->uf);
    c.lat = m->latitude;
    c.lon = m->longitude;
    return c;
}

static void carregar_cache(void) {
    FILE *f = fopen(ARQ_CACHE, "r");
    if (!f) return;
    char linha[300];
    while (total_cidades < MAX_MUN && fgets(linha, sizeof(linha), f)) {
        Cidade c;
        if (sscanf(linha, "%d;%2[^;];%lf;%lf;%127[^\r\n]",
                   &c.codigo, c.uf, &c.lat, &c.lon, c.nome) == 5
            && procurar(c.codigo) < 0) {
            cidades[total_cidades++] = c;
        }
    }
    fclose(f);
}

static int coletar(int codigo, const char *nome, void *contexto) {
    (void)nome;
    Lista *l = (Lista *)contexto;
    if (l->total >= MAX_MUN) return 0;
    l->codigos[l->total++] = codigo;
    return 1;
}

static int comparar_codigo(const void *a, const void *b) {
    return ((const Cidade *)a)->codigo - ((const Cidade *)b)->codigo;
}

static void carregar_dados(void) {
    carregar_cache();
    printf("%d municipios lidos do arquivo de cache.\n", total_cidades);

    IbgeStatus status = ibgeListarMunicipios(coletar, &lista);
    if (status != IBGE_OK) {
        printf("Aviso: sem acesso a API (%s). Usando apenas o cache.\n",
               ibgeStatusMensagem(status));
    } else {
        FILE *arq = fopen(ARQ_CACHE, "a");
        int falhas = 0;
        for (int i = 0; i < lista.total && total_cidades < MAX_MUN; i++) {
            if (procurar(lista.codigos[i]) >= 0) continue;

            Municipio m;
            if (ibgeBuscarMunicipio(lista.codigos[i], &m) != IBGE_OK) {
                falhas++;
                continue;
            }
            Cidade c = converter(&m);
            cidades[total_cidades++] = c;
            if (arq) {
                fprintf(arq, "%d;%s;%.6f;%.6f;%s\n", c.codigo, c.uf, c.lat, c.lon, c.nome);
                fflush(arq);
            }
        }
        if (arq) fclose(arq);
        if (falhas > 0) {
            printf("Aviso: %d municipio(s) ficaram de fora por falha da API.\n", falhas);
        }
    }

    qsort(cidades, total_cidades, sizeof(Cidade), comparar_codigo);
    printf("%d municipios disponiveis.\n", total_cidades);
}

static int obter_cidade(int codigo, Cidade *saida) {
    Municipio m;
    if (ibgeBuscarMunicipio(codigo, &m) == IBGE_OK) {
        *saida = converter(&m);
        return 1;
    }
    int i = procurar(codigo);
    if (i < 0) return 0;
    printf("Aviso: API indisponivel, usando o cache para %s.\n", cidades[i].nome);
    *saida = cidades[i];
    return 1;
}

static void questao1(void) {
    Cidade pdf, mossoro;
    if (!obter_cidade(COD_PAU_DOS_FERROS, &pdf) || !obter_cidade(COD_MOSSORO, &mossoro)) {
        printf("Nao foi possivel obter os municipios.\n");
        return;
    }

    const Cidade *par[2] = {&pdf, &mossoro};
    for (int i = 0; i < 2; i++) {
        printf("%s (%s) | codigo IBGE: %d | latitude: %.6f | longitude: %.6f\n",
               par[i]->nome, par[i]->uf, par[i]->codigo, par[i]->lat, par[i]->lon);
    }
    printf("Distancia em linha reta: %.2f km\n", distancia(&pdf, &mossoro));
    printf("Essa e a distancia de grande circulo, e nao a distancia por rodovias.\n");
}

static int comparar_proximidade(const void *a, const void *b) {
    double da = ((const Proximidade *)a)->dist;
    double db = ((const Proximidade *)b)->dist;
    if (da < db) return -1;
    if (da > db) return 1;
    return 0;
}

static int na_regiao(const Cidade *c) {
    int uf = c->codigo / 100000;
    return uf == UF_CE || uf == UF_RN || uf == UF_PB;
}

static void questao2(void) {
    static Proximidade p[MAX_GRAFO];
    int origem = procurar(COD_PAU_DOS_FERROS);
    int n = 0;
    if (origem < 0) {
        printf("Pau dos Ferros nao encontrado.\n");
        return;
    }

    for (int i = 0; i < total_cidades && n < MAX_GRAFO; i++) {
        if (i == origem || !na_regiao(&cidades[i])) continue;
        p[n].indice = i;
        p[n].dist = distancia(&cidades[origem], &cidades[i]);
        n++;
    }
    qsort(p, n, sizeof(Proximidade), comparar_proximidade);

    printf("10 municipios mais proximos de %s:\n", cidades[origem].nome);
    for (int i = 0; i < 10 && i < n; i++) {
        const Cidade *c = &cidades[p[i].indice];
        printf("%2d. %s (%s) | codigo %d | %.2f km\n",
               i + 1, c->nome, c->uf, c->codigo, p[i].dist);
    }
}

static void questao3(void) {
    int pdf = procurar(COD_PAU_DOS_FERROS);
    int mossoro = procurar(COD_MOSSORO);
    int n = 0;
    if (pdf < 0 || mossoro < 0) {
        printf("Cidades de referencia nao encontradas.\n");
        return;
    }

    printf("Municipios do RN a ate 100 km de Mossoro e de Pau dos Ferros:\n");
    for (int i = 0; i < total_cidades; i++) {
        if (cidades[i].codigo / 100000 != UF_RN) continue;
        double d1 = distancia(&cidades[pdf], &cidades[i]);
        double d2 = distancia(&cidades[mossoro], &cidades[i]);
        if (d1 <= 100.0 && d2 <= 100.0) {
            printf("%3d. %s | Pau dos Ferros: %.2f km | Mossoro: %.2f km\n",
                   ++n, cidades[i].nome, d1, d2);
        }
    }
    printf("Total: %d municipios\n", n);
}

static int montar_grafo(int *vertices, int so_rn, double limite, int *arestas) {
    int n = 0;
    for (int i = 0; i < total_cidades && n < MAX_GRAFO; i++) {
        int entra = so_rn ? cidades[i].codigo / 100000 == UF_RN : na_regiao(&cidades[i]);
        if (entra) vertices[n++] = i;
    }

    memset(matriz, 0, sizeof(matriz));
    *arestas = 0;
    for (int i = 0; i < n; i++) {
        for (int j = i + 1; j < n; j++) {
            double d = distancia(&cidades[vertices[i]], &cidades[vertices[j]]);
            if (d <= limite) {
                matriz[i][j] = d;
                matriz[j][i] = d;
                (*arestas)++;
            }
        }
    }
    return n;
}

static int posicao(const int *vertices, int n, int codigo) {
    for (int i = 0; i < n; i++) {
        if (cidades[vertices[i]].codigo == codigo) return i;
    }
    return -1;
}

static void mostrar_caminho(const int *vertices, const int *pai, int destino) {
    int caminho[MAX_GRAFO], tam = 0;
    double total = 0.0;
    for (int v = destino; v != -1; v = pai[v]) caminho[tam++] = v;

    printf("Rota com %d trechos:\n", tam - 1);
    for (int k = tam - 1; k >= 0; k--) {
        const Cidade *c = &cidades[vertices[caminho[k]]];
        if (k == tam - 1) {
            printf("   %s - %s (partida)\n", c->nome, c->uf);
        } else {
            double trecho = matriz[caminho[k + 1]][caminho[k]];
            total += trecho;
            printf("   -> %s - %s (%.2f km)\n", c->nome, c->uf, trecho);
        }
    }
    printf("Distancia total: %.2f km\n", total);
}

static void questao5(void) {
    int vertices[MAX_GRAFO], arestas;
    int n = montar_grafo(vertices, 1, 20.0, &arestas);
    int origem = posicao(vertices, n, COD_PAU_DOS_FERROS);
    int destino = posicao(vertices, n, COD_NATAL);
    printf("Grafo: %d vertices, %d arestas (limite de 20 km)\n", n, arestas);
    if (origem < 0 || destino < 0) {
        printf("Pau dos Ferros ou Natal nao encontrados.\n");
        return;
    }

    int fila[MAX_GRAFO], ini = 0, fim = 0;
    int visitado[MAX_GRAFO] = {0};
    int pai[MAX_GRAFO];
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
    printf("A BFS a partir de Pau dos Ferros alcancou %d municipios.\n", fim);

    if (!visitado[destino]) {
        printf("NAO existe rota: conexoes de ate 20 km nao ligam Pau dos Ferros a Natal.\n");
        return;
    }
    mostrar_caminho(vertices, pai, destino);
}

static void questao6(void) {
    int vertices[MAX_GRAFO], arestas;
    int n = montar_grafo(vertices, 0, 30.0, &arestas);
    int origem = posicao(vertices, n, COD_PAU_DOS_FERROS);
    int destino = posicao(vertices, n, COD_JOAO_PESSOA);
    printf("Grafo: %d vertices, %d arestas (limite de 30 km)\n", n, arestas);
    if (origem < 0 || destino < 0) {
        printf("Pau dos Ferros ou Joao Pessoa nao encontrados.\n");
        return;
    }

    double dist[MAX_GRAFO];
    int visitado[MAX_GRAFO] = {0};
    int pai[MAX_GRAFO];
    for (int i = 0; i < n; i++) {
        dist[i] = INF;
        pai[i] = -1;
    }
    dist[origem] = 0.0;

    for (int rodada = 0; rodada < n; rodada++) {
        int u = -1;
        for (int i = 0; i < n; i++) {
            if (!visitado[i] && dist[i] < INF && (u == -1 || dist[i] < dist[u])) u = i;
        }
        if (u == -1 || u == destino) break;
        visitado[u] = 1;

        for (int v = 0; v < n; v++) {
            if (matriz[u][v] > 0 && !visitado[v] && dist[u] + matriz[u][v] < dist[v]) {
                dist[v] = dist[u] + matriz[u][v];
                pai[v] = u;
            }
        }
    }

    if (dist[destino] >= INF) {
        printf("NAO existe rota com trechos de ate 30 km.\n");
        return;
    }
    mostrar_caminho(vertices, pai, destino);
}

static void questao7(void) {
    static const char *ufs[27] = {
        "AC", "AL", "AM", "AP", "BA", "CE", "DF", "ES", "GO", "MA", "MG", "MS", "MT", "PA",
        "PB", "PE", "PI", "PR", "RJ", "RN", "RO", "RR", "RS", "SC", "SE", "SP", "TO"
    };
    static int grau[MAX_MUN];
    static int outra[MAX_MUN];
    long arestas = 0;
    int n = total_cidades;

    memset(grau, 0, sizeof(grau));
    memset(outra, 0, sizeof(outra));

    for (int i = 0; i < n; i++) {
        for (int j = i + 1; j < n; j++) {
            if (distancia(&cidades[i], &cidades[j]) <= 15.0) {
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
    printf("Grafo: %d vertices, %ld arestas (limite de 15 km)\n", n, arestas);
    printf("UF | Municipio | Codigo IBGE | Vizinhos (de outra UF)\n");

    for (int u = 0; u < 27; u++) {
        int maximo = -1;
        for (int i = 0; i < n; i++) {
            if (strcmp(cidades[i].uf, ufs[u]) == 0 && grau[i] > maximo) maximo = grau[i];
        }
        for (int i = 0; i < n; i++) {
            if (strcmp(cidades[i].uf, ufs[u]) == 0 && grau[i] == maximo) {
                printf("%s | %s | %d | %d (%d)\n",
                       ufs[u], cidades[i].nome, cidades[i].codigo, grau[i], outra[i]);
            }
        }
    }
}

typedef struct {
    const char *nome;
    int codigo;
    double lat;
    double lon;
} CidadeTsp;

static const CidadeTsp tsp[N_TSP] = {
    {"Acari", 2400109, -6.423950, -36.639350},
    {"Assú", 2400208, -5.592250, -37.005600},
    {"Afonso Bezerra", 2400307, -5.484150, -36.650150},
    {"Água Nova", 2400406, -6.208850, -38.314950},
    {"Alexandria", 2400505, -6.365650, -37.984400},
    {"Almino Afonso", 2400604, -6.156850, -37.748900},
    {"Alto do Rodrigues", 2400703, -5.342750, -36.687700},
    {"Angicos", 2400802, -5.642400, -36.516700},
    {"Antônio Martins", 2400901, -6.213250, -37.920050},
    {"Apodi", 2401008, -5.628800, -37.865950},
    {"Areia Branca", 2401107, -5.021650, -37.004300},
    {"Arez", 2401206, -6.195250, -35.204450},
    {"Baía Formosa", 2401404, -6.419300, -35.047900},
    {"Baraúna", 2401453, -5.081900, -37.627650},
    {"Barcelona", 2401503, -5.985350, -35.933300},
    {"Bento Fernandes", 2401602, -5.670900, -35.786900},
    {"Bodó", 2401651, -5.954100, -36.440700},
    {"Bom Jesus", 2401701, -6.005900, -35.593800},
    {"Brejinho", 2401800, -6.215850, -35.387900}
};

static double dist_tsp[N_TSP][N_TSP];

static double custo_total(const int *rota) {
    double total = 0.0;
    for (int i = 0; i < N_TSP; i++) {
        total += dist_tsp[rota[i]][rota[i + 1]];
    }
    return total;
}

static void inverter(int *rota, int i, int j) {
    while (i < j) {
        int tmp = rota[i];
        rota[i] = rota[j];
        rota[j] = tmp;
        i++;
        j--;
    }
}

static void gerar_svg(const int *rota, double total) {
    const double W = 900.0, H = 650.0, M = 80.0;
    double minLat = tsp[0].lat, maxLat = tsp[0].lat;
    double minLon = tsp[0].lon, maxLon = tsp[0].lon;
    double x[N_TSP], y[N_TSP];

    for (int i = 1; i < N_TSP; i++) {
        if (tsp[i].lat < minLat) minLat = tsp[i].lat;
        if (tsp[i].lat > maxLat) maxLat = tsp[i].lat;
        if (tsp[i].lon < minLon) minLon = tsp[i].lon;
        if (tsp[i].lon > maxLon) maxLon = tsp[i].lon;
    }
    for (int i = 0; i < N_TSP; i++) {
        x[i] = M + (tsp[i].lon - minLon) / (maxLon - minLon) * (W - 2 * M);
        y[i] = M + (maxLat - tsp[i].lat) / (maxLat - minLat) * (H - 2 * M);
    }

    FILE *f = fopen(ARQ_MAPA, "w");
    if (!f) {
        fprintf(stderr, "Nao foi possivel criar o mapa.\n");
        return;
    }
    fprintf(f, "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n");
    fprintf(f, "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%.0f\" height=\"%.0f\" viewBox=\"0 0 %.0f %.0f\">\n",
            W, H, W, H);
    fprintf(f, "<rect width=\"100%%\" height=\"100%%\" fill=\"white\"/>\n");
    fprintf(f, "<text x=\"20\" y=\"30\" font-size=\"16\" font-family=\"sans-serif\">Rota do caixeiro viajante - 19 municipios do RN (partida em Acari) - total %.2f km</text>\n", total);

    for (int k = 0; k < N_TSP; k++) {
        int a = rota[k], b = rota[k + 1];
        fprintf(f, "<line x1=\"%.1f\" y1=\"%.1f\" x2=\"%.1f\" y2=\"%.1f\" stroke=\"#2563eb\" stroke-width=\"2\"/>\n",
                x[a], y[a], x[b], y[b]);
    }
    for (int k = 0; k < N_TSP; k++) {
        int c = rota[k];
        fprintf(f, "<circle cx=\"%.1f\" cy=\"%.1f\" r=\"5\" fill=\"%s\"/>\n",
                x[c], y[c], k == 0 ? "#dc2626" : "#111827");
        fprintf(f, "<text x=\"%.1f\" y=\"%.1f\" font-size=\"12\" font-family=\"sans-serif\">%d. %s</text>\n",
                x[c] + 8, y[c] - 8, k + 1, tsp[c].nome);
    }
    fprintf(f, "</svg>\n");
    fclose(f);
}

static void questao8(void) {
    int rota[N_TSP + 1];
    int visitado[N_TSP] = {0};

    for (int i = 0; i < N_TSP; i++) {
        for (int j = 0; j < N_TSP; j++) {
            dist_tsp[i][j] = haversine(tsp[i].lat, tsp[i].lon,
                                   tsp[j].lat, tsp[j].lon);
        }
    }

    rota[0] = 0;
    visitado[0] = 1;
    for (int k = 1; k < N_TSP; k++) {
        int atual = rota[k - 1];
        int melhor = -1;
        for (int j = 0; j < N_TSP; j++) {
            if (!visitado[j] && (melhor == -1 || dist_tsp[atual][j] < dist_tsp[atual][melhor])) {
                melhor = j;
            }
        }
        rota[k] = melhor;
        visitado[melhor] = 1;
    }
    rota[N_TSP] = 0;
    double custo_vizinho = custo_total(rota);

    int melhorou = 1;
    while (melhorou) {
        melhorou = 0;
        for (int i = 1; i < N_TSP - 1; i++) {
            for (int j = i + 1; j < N_TSP; j++) {
                int a = rota[i - 1], b = rota[i], c = rota[j], e = rota[j + 1];
                double delta = dist_tsp[a][c] + dist_tsp[b][e] - dist_tsp[a][b] - dist_tsp[c][e];
                if (delta < -1e-9) {
                    inverter(rota, i, j);
                    melhorou = 1;
                }
            }
        }
    }
    double custo_final = custo_total(rota);

    printf("Rota inicial (vizinho mais proximo): %.2f km\n", custo_vizinho);
    printf("Rota final (apos 2-opt):             %.2f km\n\n", custo_final);

    printf("Ordem de visitacao e distancia de cada trecho:\n");
    for (int k = 0; k < N_TSP; k++) {
        int a = rota[k], b = rota[k + 1];
        printf("%2d. %s -> %s: %.2f km\n", k + 1, tsp[a].nome, tsp[b].nome, dist_tsp[a][b]);
    }
    printf("\nDistancia total da rota: %.2f km\n", custo_final);

    gerar_svg(rota, custo_final);
    printf("Mapa salvo em atividade/mapa_q8.svg\n");
}

static void executar(int q) {
    printf("\n===== Questao %d =====\n", q);
    switch (q) {
        case 1: questao1(); break;
        case 2: questao2(); break;
        case 3: questao3(); break;
        case 5: questao5(); break;
        case 6: questao6(); break;
        case 7: questao7(); break;
        case 8: questao8(); break;
    }
}

int main(void) {
    carregar_dados();

    int opcao;
    for (;;) {
        printf("\nEscolha a questao (1, 2, 3, 5, 6, 7 ou 8), 9 para todas ou 0 para sair: ");
        fflush(stdout);
        if (scanf("%d", &opcao) != 1 || opcao == 0) break;

        if (opcao == 9) {
            const int todas[] = {1, 2, 3, 5, 6, 7, 8};
            for (int i = 0; i < 7; i++) executar(todas[i]);
        } else if (opcao >= 1 && opcao <= 8 && opcao != 4) {
            executar(opcao);
        } else {
            printf("Opcao invalida.\n");
        }
    }
    return 0;
}
