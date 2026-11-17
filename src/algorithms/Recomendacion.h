#pragma once

// Recomendación de un algoritmo según el tamaño de la instancia (ver docs/IMPLEMENTACION.md,
// sección 7).

#include <cstddef>
#include <string>

#include "core/Modelo.h"

namespace routeopt {

// Hasta este tamaño la instancia se considera pequeña. El tramo mediano llega hasta
// kMaxClientesHeldKarp (Algoritmos.h); por encima, la instancia es grande.
constexpr std::size_t kMaxClientesPequena = 10;

struct Recomendacion {
    Algoritmo algoritmo = Algoritmo::NearestNeighbor;
    std::string categoria;  // "pequena", "mediana" o "grande", como aparece en el JSON.
    std::string motivo;     // Explicación para mostrar al usuario.
};

// Pequeña: Backtracking. Mediana: Held-Karp. Grande: Nearest Neighbor.
Recomendacion recomendarAlgoritmo(std::size_t clientes);

}  // namespace routeopt
