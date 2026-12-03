#include <stdio.h>
#include <math.h>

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

int main(void) {
    double d = haversine(-5.801900, -35.222700, -6.102950, -38.158300);
    printf("Natal - Pau dos Ferros: %.2f km\n", d);
    return 0;
}
