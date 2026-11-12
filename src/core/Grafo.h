#pragma once

// Construcción del grafo y propiedades de su matriz de distancias.

#include <vector>

#include "core/Modelo.h"

namespace routeopt {

// Matriz de distancias euclidianas (double, sin redondeo) entre todas las ubicaciones.
// Requiere que todas las ubicaciones tengan coordenadas; si falta alguna lanza std::invalid_argument.
std::vector<std::vector<double>> construirMatrizEuclidiana(const std::vector<Ubicacion>& ubicaciones);

// d[i][j] == d[j][i] para todo par (con tolerancia). Requiere una matriz cuadrada.
bool esSimetrica(const Grafo& grafo);

// d[i][k] <= d[i][j] + d[j][k] para toda terna (con tolerancia). Requiere una matriz cuadrada.
// Es la condición del TSP métrico, necesaria para la garantía de factor 2 de Prim + DFS.
// Costo O(V³).
bool cumpleDesigualdadTriangular(const Grafo& grafo);

}  // namespace routeopt
