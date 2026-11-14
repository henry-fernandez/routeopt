#pragma once

// Matrices aleatorias reproducibles para las pruebas de algoritmos.

#include <cstdint>
#include <random>
#include <string>
#include <vector>

#include "core/Grafo.h"
#include "core/Modelo.h"

namespace prueba {

// Simétrica: distancias euclidianas entre coordenadas enteras en [0, 1000] (cumple la desigualdad
// triangular). Asimétrica: enteros independientes en [1, 100] para cada par (i, j).
inline routeopt::Grafo grafoAleatorio(std::size_t n, std::uint64_t semilla, bool simetrico) {
    std::mt19937_64 generador(semilla);
    routeopt::Grafo grafo;
    if (simetrico) {
        std::vector<routeopt::Ubicacion> ubicaciones;
        for (std::size_t i = 0; i <= n; ++i) {
            const auto x = static_cast<double>(generador() % 1001);
            const auto y = static_cast<double>(generador() % 1001);
            ubicaciones.push_back({"U" + std::to_string(i), "U", routeopt::Coordenadas{x, y}});
        }
        grafo.distancias = routeopt::construirMatrizEuclidiana(ubicaciones);
    } else {
        grafo.distancias.assign(n + 1, std::vector<double>(n + 1, 0.0));
        for (std::size_t i = 0; i <= n; ++i) {
            for (std::size_t j = 0; j <= n; ++j) {
                if (i != j) {
                    grafo.distancias[i][j] = static_cast<double>(1 + generador() % 100);
                }
            }
        }
    }
    return grafo;
}

}  // namespace prueba
