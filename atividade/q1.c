#include <stdio.h>
#include <math.h>
#include "ibge_api.h"

#define PI 3.14159265358979323846
#define RAIO_TERRA 6371.0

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

static void mostrar(const Municipio *m) {
    printf("%s (%s) | codigo IBGE: %d | latitude: %.6f | longitude: %.6f\n",
           m->nome, m->uf, m->codigo, m->latitude, m->longitude);
}

int main(void) {
    Municipio pauDosFerros, mossoro;
    IbgeStatus status;

    status = ibgeBuscarMunicipio(2409407, &pauDosFerros);
    if (status != IBGE_OK) {
        fprintf(stderr, "Erro ao buscar Pau dos Ferros: %s\n", ibgeStatusMensagem(status));
        return 1;
    }

    status = ibgeBuscarMunicipio(2408003, &mossoro);
    if (status != IBGE_OK) {
        fprintf(stderr, "Erro ao buscar Mossoro: %s\n", ibgeStatusMensagem(status));
        return 1;
    }

    mostrar(&pauDosFerros);
    mostrar(&mossoro);

    double d = haversine(pauDosFerros.latitude, pauDosFerros.longitude,
                         mossoro.latitude, mossoro.longitude);
    printf("Distancia em linha reta (grande circulo): %.2f km\n", d);
    return 0;
}
