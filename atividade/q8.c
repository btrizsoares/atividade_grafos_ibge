#include <stdio.h>
#include <math.h>

#define PI 3.14159265358979323846
#define RAIO_TERRA 6371.0
#define N 19

typedef struct {
    const char *nome;
    int codigo;
    double lat;
    double lon;
} Cidade;

static const Cidade cidades[N] = {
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

static double dist[N][N];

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

static double custo_total(const int *rota) {
    double total = 0.0;
    for (int i = 0; i < N; i++) {
        total += dist[rota[i]][rota[i + 1]];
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
    double minLat = cidades[0].lat, maxLat = cidades[0].lat;
    double minLon = cidades[0].lon, maxLon = cidades[0].lon;
    double x[N], y[N];

    for (int i = 1; i < N; i++) {
        if (cidades[i].lat < minLat) minLat = cidades[i].lat;
        if (cidades[i].lat > maxLat) maxLat = cidades[i].lat;
        if (cidades[i].lon < minLon) minLon = cidades[i].lon;
        if (cidades[i].lon > maxLon) maxLon = cidades[i].lon;
    }
    for (int i = 0; i < N; i++) {
        x[i] = M + (cidades[i].lon - minLon) / (maxLon - minLon) * (W - 2 * M);
        y[i] = M + (maxLat - cidades[i].lat) / (maxLat - minLat) * (H - 2 * M);
    }

    FILE *f = fopen("atividade/mapa_q8.svg", "w");
    if (!f) {
        fprintf(stderr, "Nao foi possivel criar atividade/mapa_q8.svg\n");
        return;
    }
    fprintf(f, "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n");
    fprintf(f, "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%.0f\" height=\"%.0f\" viewBox=\"0 0 %.0f %.0f\">\n",
            W, H, W, H);
    fprintf(f, "<rect width=\"100%%\" height=\"100%%\" fill=\"white\"/>\n");
    fprintf(f, "<text x=\"20\" y=\"30\" font-size=\"16\" font-family=\"sans-serif\">Rota do caixeiro viajante - 19 municipios do RN (partida em Acari) - total %.2f km</text>\n", total);

    for (int k = 0; k < N; k++) {
        int a = rota[k], b = rota[k + 1];
        fprintf(f, "<line x1=\"%.1f\" y1=\"%.1f\" x2=\"%.1f\" y2=\"%.1f\" stroke=\"#2563eb\" stroke-width=\"2\"/>\n",
                x[a], y[a], x[b], y[b]);
    }
    for (int k = 0; k < N; k++) {
        int c = rota[k];
        fprintf(f, "<circle cx=\"%.1f\" cy=\"%.1f\" r=\"5\" fill=\"%s\"/>\n",
                x[c], y[c], k == 0 ? "#dc2626" : "#111827");
        fprintf(f, "<text x=\"%.1f\" y=\"%.1f\" font-size=\"12\" font-family=\"sans-serif\">%d. %s</text>\n",
                x[c] + 8, y[c] - 8, k + 1, cidades[c].nome);
    }
    fprintf(f, "</svg>\n");
    fclose(f);
}

int main(void) {
    int rota[N + 1];
    int visitado[N] = {0};

    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            dist[i][j] = haversine(cidades[i].lat, cidades[i].lon,
                                   cidades[j].lat, cidades[j].lon);
        }
    }

    rota[0] = 0;
    visitado[0] = 1;
    for (int k = 1; k < N; k++) {
        int atual = rota[k - 1];
        int melhor = -1;
        for (int j = 0; j < N; j++) {
            if (!visitado[j] && (melhor == -1 || dist[atual][j] < dist[atual][melhor])) {
                melhor = j;
            }
        }
        rota[k] = melhor;
        visitado[melhor] = 1;
    }
    rota[N] = 0;
    double custo_vizinho = custo_total(rota);

    int melhorou = 1;
    while (melhorou) {
        melhorou = 0;
        for (int i = 1; i < N - 1; i++) {
            for (int j = i + 1; j < N; j++) {
                int a = rota[i - 1], b = rota[i], c = rota[j], e = rota[j + 1];
                double delta = dist[a][c] + dist[b][e] - dist[a][b] - dist[c][e];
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
    for (int k = 0; k < N; k++) {
        int a = rota[k], b = rota[k + 1];
        printf("%2d. %s -> %s: %.2f km\n", k + 1, cidades[a].nome, cidades[b].nome, dist[a][b]);
    }
    printf("\nDistancia total da rota: %.2f km\n", custo_final);

    gerar_svg(rota, custo_final);
    printf("Mapa salvo em atividade/mapa_q8.svg\n");
    return 0;
}
