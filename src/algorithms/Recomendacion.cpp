#include "algorithms/Recomendacion.h"

#include "algorithms/Algoritmos.h"

namespace routeopt {

Recomendacion recomendarAlgoritmo(std::size_t clientes) {
    const std::string maxPequena = std::to_string(kMaxClientesPequena);
    const std::string maxMediana = std::to_string(kMaxClientesHeldKarp);

    Recomendacion recomendacion;
    if (clientes <= kMaxClientesPequena) {
        recomendacion.algoritmo = Algoritmo::Backtracking;
        recomendacion.categoria = "pequena";
        recomendacion.motivo = "Instancia pequeña (hasta " + maxPequena +
                               " clientes): obtiene la ruta óptima en milisegundos con memoria mínima";
    } else if (clientes <= kMaxClientesHeldKarp) {
        recomendacion.algoritmo = Algoritmo::HeldKarp;
        recomendacion.categoria = "mediana";
        recomendacion.motivo = "Instancia mediana (de " + std::to_string(kMaxClientesPequena + 1) + " a " +
                               maxMediana + " clientes): obtiene la ruta óptima mucho más rápido que " +
                               "Backtracking, a cambio de más memoria";
    } else {
        recomendacion.algoritmo = Algoritmo::NearestNeighbor;
        recomendacion.categoria = "grande";
        recomendacion.motivo = "Instancia grande (más de " + maxMediana +
                               " clientes): los algoritmos exactos no son viables; construye una ruta en " +
                               "tiempo O(n²), sin garantía de calidad. Prim + DFS es la alternativa con " +
                               "garantía de factor 2 si las distancias son simétricas y cumplen la " +
                               "desigualdad triangular";
    }
    return recomendacion;
}

}  // namespace routeopt
