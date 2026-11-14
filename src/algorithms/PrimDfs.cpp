// Prim + DFS: aproximación basada en el árbol de expansión mínima (MST).
//
// 1. Prim construye el MST desde el almacén. Versión con arreglos, O(V²), adecuada para grafos
//    completos: en cada paso se agrega el vértice fuera del árbol con la arista más barata hacia él.
// 2. Un recorrido DFS en preorden del árbol, desde el almacén, da el orden de visita. Volver al
//    almacén al final cierra el ciclo.
//
// Garantía (TSP métrico): si la matriz es simétrica y cumple la desigualdad triangular, el costo es
// como máximo 2 veces el óptimo. Recorrer el árbol ida y vuelta cuesta 2 · MST, saltarse los
// vértices repetidos no aumenta el costo (desigualdad triangular) y MST <= óptimo (quitar una arista
// del ciclo óptimo deja un árbol). La comprobación de simetría la hace ejecutarAlgoritmo().
//
// Desempate: ante claves iguales se elige el vértice de menor índice, y los hijos de cada nodo del
// árbol se visitan en orden creciente.

#include <limits>

#include "algorithms/Algoritmos.h"

namespace routeopt {

SolucionAlgoritmo resolverPrimDfs(const Grafo& grafo) {
    const auto& d = grafo.distancias;
    const std::size_t V = grafo.numVertices();
    std::uint64_t operaciones = 0;

    // --- Prim ---
    // clave[v]: costo de la arista más barata que conecta v con el árbol; padre[v]: su otro extremo.
    std::vector<double> clave(V, std::numeric_limits<double>::infinity());
    std::vector<int> padre(V, -1);
    std::vector<char> enArbol(V, 0);
    clave[0] = 0.0;

    for (std::size_t paso = 0; paso < V; ++paso) {
        std::size_t u = V;  // V significa "aún no elegido".
        for (std::size_t v = 0; v < V; ++v) {
            if (!enArbol[v] && (u == V || clave[v] < clave[u])) {
                u = v;
            }
        }
        enArbol[u] = 1;
        for (std::size_t v = 0; v < V; ++v) {
            if (enArbol[v]) {
                continue;
            }
            ++operaciones;
            if (d[u][v] < clave[v]) {
                clave[v] = d[u][v];
                padre[v] = static_cast<int>(u);
            }
        }
    }

    // Lista de hijos de cada vértice; al recorrer v en orden creciente quedan ordenados.
    std::vector<std::vector<int>> hijos(V);
    for (std::size_t v = 1; v < V; ++v) {
        hijos[static_cast<std::size_t>(padre[v])].push_back(static_cast<int>(v));
    }

    // --- DFS en preorden con pila explícita ---
    std::vector<int> ruta;
    ruta.reserve(V + 1);
    std::vector<int> pila{0};
    pila.reserve(V);
    while (!pila.empty()) {
        const int u = pila.back();
        pila.pop_back();
        ruta.push_back(u);
        const auto& hijosDeU = hijos[static_cast<std::size_t>(u)];
        // Se apilan al revés para que el hijo de menor índice salga primero.
        for (auto it = hijosDeU.rbegin(); it != hijosDeU.rend(); ++it) {
            pila.push_back(*it);
        }
    }
    ruta.push_back(0);

    SolucionAlgoritmo solucion;
    solucion.ruta = ruta;
    solucion.operaciones = operaciones;
    // clave + padre + enArbol + listas de hijos (V listas, V - 1 hijos en total) + pila + ruta.
    solucion.memoriaBytes = V * sizeof(double) + V * sizeof(int) + V * sizeof(char) +
                            V * sizeof(std::vector<int>) + (V - 1) * sizeof(int) + V * sizeof(int) +
                            ruta.size() * sizeof(int);
    return solucion;
}

}  // namespace routeopt
