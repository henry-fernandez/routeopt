#include "core/Grafo.h"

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
