// Nearest Neighbor (vecino más cercano): heurística voraz.
//
// Desde el almacén, se viaja siempre al cliente no visitado más cercano a la posición actual; al
// visitar todos, se vuelve al almacén. Cada decisión es la mejor local, sin revisar decisiones
// anteriores, por eso es rápida (O(n²)) pero no garantiza el óptimo.
//
// Funciona con matrices asimétricas: usa la distancia en el sentido del viaje, d(actual, j).
// Desempate: ante distancias iguales se elige el cliente de menor índice.

#include <limits>

#include "algorithms/Algoritmos.h"

namespace routeopt {

SolucionAlgoritmo resolverNearestNeighbor(const Grafo& grafo) {
    const auto& d = grafo.distancias;
    const std::size_t n = grafo.numClientes();
    std::uint64_t operaciones = 0;

    std::vector<char> visitado(n + 1, 0);
    visitado[0] = 1;
    std::vector<int> ruta;
    ruta.reserve(n + 2);
    ruta.push_back(0);

    std::size_t actual = 0;
    for (std::size_t paso = 0; paso < n; ++paso) {
        // Buscar el cliente no visitado más cercano a la posición actual.
        std::size_t elegido = 0;
        double distanciaElegida = std::numeric_limits<double>::infinity();
        for (std::size_t j = 1; j <= n; ++j) {
            if (visitado[j]) {
                continue;
            }
            ++operaciones;
            if (d[actual][j] < distanciaElegida) {  // Estricto: ante un empate gana el menor índice.
                elegido = j;
                distanciaElegida = d[actual][j];
            }
        }
        visitado[elegido] = 1;
        ruta.push_back(static_cast<int>(elegido));
        actual = elegido;
    }
    ruta.push_back(0);

    SolucionAlgoritmo solucion;
    solucion.ruta = ruta;
    solucion.operaciones = operaciones;
    solucion.memoriaBytes = visitado.size() * sizeof(char) + ruta.size() * sizeof(int);
    return solucion;
}

}  // namespace routeopt
