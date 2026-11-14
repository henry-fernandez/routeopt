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

namespace {

// Recorrido en preorden: primero el vértice y después cada uno de sus hijos, en orden creciente.
void recorrerEnPreorden(const std::vector<std::vector<std::size_t>>& hijos, std::size_t u,
                        std::vector<int>& ruta) {
    ruta.push_back(static_cast<int>(u));
    for (const std::size_t hijo : hijos[u]) {
        recorrerEnPreorden(hijos, hijo, ruta);
    }
}

}  // namespace

SolucionAlgoritmo resolverPrimDfs(const Grafo& grafo) {
    const auto& d = grafo.distancias;
    const std::size_t V = grafo.numVertices();
    std::uint64_t operaciones = 0;

    // Prim: el árbol crece desde el almacén. clave[v] es el costo de la arista más barata que
    // conecta v con el árbol y padre[v], su otro extremo. padre[0] no se usa: el almacén es la raíz.
    std::vector<double> clave(V, std::numeric_limits<double>::infinity());
    std::vector<std::size_t> padre(V, 0);
    std::vector<char> enArbol(V, 0);
    clave[0] = 0.0;

    for (std::size_t paso = 0; paso < V; ++paso) {
        // Elegir el vértice fuera del árbol con la clave más baja (ante un empate, el de menor índice).
        std::size_t u = V;  // V significa "aún no elegido".
        for (std::size_t v = 0; v < V; ++v) {
            if (!enArbol[v] && (u == V || clave[v] < clave[u])) {
                u = v;
            }
        }
        enArbol[u] = 1;
        // Con u ya en el árbol, quizá a algún vértice le conviene más conectarse a través de u.
        for (std::size_t v = 0; v < V; ++v) {
            if (enArbol[v]) {
                continue;
            }
            ++operaciones;
            if (d[u][v] < clave[v]) {
                clave[v] = d[u][v];
                padre[v] = u;
            }
        }
    }

    // Lista de hijos de cada vértice; al recorrer v en orden creciente quedan ordenados.
    std::vector<std::vector<std::size_t>> hijos(V);
    for (std::size_t v = 1; v < V; ++v) {
        hijos[padre[v]].push_back(v);
    }

    // DFS: recorrer el árbol en preorden desde el almacén da el orden de visita.
    std::vector<int> ruta;
    ruta.reserve(V + 1);
    recorrerEnPreorden(hijos, 0, ruta);
    ruta.push_back(0);  // Volver al almacén.

    SolucionAlgoritmo solucion;
    solucion.ruta = ruta;
    solucion.operaciones = operaciones;
    // clave + padre + enArbol + listas de hijos (V listas, V - 1 hijos en total) + ruta. Como en
    // Backtracking, no incluye la pila de llamadas recursivas, cuyo tamaño depende del compilador.
    solucion.memoriaBytes = V * sizeof(double) + V * sizeof(std::size_t) + V * sizeof(char) +
                            V * sizeof(std::vector<std::size_t>) + (V - 1) * sizeof(std::size_t) +
                            ruta.size() * sizeof(int);
    return solucion;
}

}  // namespace routeopt
