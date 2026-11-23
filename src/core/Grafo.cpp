#include "core/Grafo.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include "core/Numerico.h"

namespace routeopt {

std::vector<std::vector<double>> construirMatrizEuclidiana(const std::vector<Ubicacion>& ubicaciones) {
    for (const Ubicacion& ubicacion : ubicaciones) {
        if (!ubicacion.coordenadas) {
            throw std::invalid_argument("La ubicación '" + ubicacion.id +
                                        "' no tiene coordenadas para calcular distancias euclidianas");
        }
    }

    const std::size_t V = ubicaciones.size();
    std::vector<std::vector<double>> distancias(V, std::vector<double>(V, 0.0));
    // Cada par se calcula una sola vez y se copia en las dos direcciones: así la matriz queda
    // exactamente simétrica.
    for (std::size_t i = 0; i < V; ++i) {
        for (std::size_t j = i + 1; j < V; ++j) {
            const double dx = ubicaciones[i].coordenadas->x - ubicaciones[j].coordenadas->x;
            const double dy = ubicaciones[i].coordenadas->y - ubicaciones[j].coordenadas->y;
            const double d = std::sqrt(dx * dx + dy * dy);
            distancias[i][j] = d;
            distancias[j][i] = d;
        }
    }
    return distancias;
}

std::vector<std::vector<double>> construirMatrizGeografica(const std::vector<Ubicacion>& ubicaciones,
                                                           const std::string& unidad) {
    double metrosPorUnidad = 1.0;
    if (unidad == "kilometros") {
        metrosPorUnidad = 1000.0;
    } else if (unidad != "metros") {
        throw std::invalid_argument("Las distancias geográficas se calculan en 'metros' o 'kilometros', no en '" +
                                    unidad + "'");
    }
    for (const Ubicacion& ubicacion : ubicaciones) {
        if (!ubicacion.coordenadas) {
            throw std::invalid_argument("La ubicación '" + ubicacion.id +
                                        "' no tiene coordenadas para calcular distancias geográficas");
        }
    }

    const double radianesPorGrado = std::acos(-1.0) / 180.0;  // acos(-1) es pi.
    const std::size_t V = ubicaciones.size();
    std::vector<std::vector<double>> distancias(V, std::vector<double>(V, 0.0));
    // Como en la matriz euclidiana, cada par se calcula una vez y se copia en las dos direcciones.
    for (std::size_t i = 0; i < V; ++i) {
        for (std::size_t j = i + 1; j < V; ++j) {
            const double latitud1 = ubicaciones[i].coordenadas->y * radianesPorGrado;
            const double latitud2 = ubicaciones[j].coordenadas->y * radianesPorGrado;
            const double difLatitud = latitud2 - latitud1;
            const double difLongitud = (ubicaciones[j].coordenadas->x - ubicaciones[i].coordenadas->x) * radianesPorGrado;

            // Haversine: a es el cuadrado de la mitad de la cuerda entre los dos puntos de una esfera
            // de radio 1, y 2 · asin(√a) el ángulo entre ellos visto desde el centro.
            const double senoLatitud = std::sin(difLatitud / 2.0);
            const double senoLongitud = std::sin(difLongitud / 2.0);
            const double a = senoLatitud * senoLatitud +
                             std::cos(latitud1) * std::cos(latitud2) * senoLongitud * senoLongitud;
            // El redondeo puede dejar √a apenas por encima de 1 en puntos opuestos; asin lo rechazaría.
            const double angulo = 2.0 * std::asin(std::min(1.0, std::sqrt(a)));
            const double d = kRadioTierraMetros * angulo / metrosPorUnidad;
            distancias[i][j] = d;
            distancias[j][i] = d;
        }
    }
    return distancias;
}

bool esSimetrica(const Grafo& grafo) {
    const auto& d = grafo.distancias;
    const std::size_t V = grafo.numVertices();
    for (std::size_t i = 0; i < V; ++i) {
        for (std::size_t j = i + 1; j < V; ++j) {
            if (!casiIguales(d[i][j], d[j][i])) {
                return false;
            }
        }
    }
    return true;
}

bool cumpleDesigualdadTriangular(const Grafo& grafo) {
    const auto& d = grafo.distancias;
    const std::size_t V = grafo.numVertices();
    for (std::size_t i = 0; i < V; ++i) {
        for (std::size_t j = 0; j < V; ++j) {
            for (std::size_t k = 0; k < V; ++k) {
                // Ir directo de i a k nunca debe costar más que pasar por j.
                if (!menorOIgual(d[i][k], d[i][j] + d[j][k])) {
                    return false;
                }
            }
        }
    }
    return true;
}

}  // namespace routeopt
