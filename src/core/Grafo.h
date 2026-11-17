#pragma once

// Construcción del grafo y propiedades de su matriz de distancias.

#include <string>
#include <vector>

#include "core/Modelo.h"

namespace routeopt {

// Radio medio de la Tierra, en metros.
constexpr double kRadioTierraMetros = 6371008.8;

// Matriz de distancias euclidianas (double, sin redondeo) entre todas las ubicaciones.
// Requiere que todas las ubicaciones tengan coordenadas; si falta alguna lanza std::invalid_argument.
std::vector<std::vector<double>> construirMatrizEuclidiana(const std::vector<Ubicacion>& ubicaciones);

// Matriz de distancias en línea recta sobre la superficie terrestre (fórmula de haversine) entre
// coordenadas geográficas en grados: x es la longitud e y la latitud. No sigue las calles.
// `unidad` indica en qué se expresa el resultado: "metros" o "kilometros". Con otra unidad, o si
// falta alguna coordenada, lanza std::invalid_argument.
std::vector<std::vector<double>> construirMatrizGeografica(const std::vector<Ubicacion>& ubicaciones,
                                                           const std::string& unidad);

// d[i][j] == d[j][i] para todo par (con tolerancia). Requiere una matriz cuadrada.
bool esSimetrica(const Grafo& grafo);

// d[i][k] <= d[i][j] + d[j][k] para toda terna (con tolerancia). Requiere una matriz cuadrada.
// Es la condición del TSP métrico, necesaria para la garantía de factor 2 de Prim + DFS.
// Costo O(V³).
bool cumpleDesigualdadTriangular(const Grafo& grafo);

}  // namespace routeopt
