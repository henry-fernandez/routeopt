#pragma once

// Algoritmos para el TSP con almacén fijo (ver docs/IMPLEMENTACION.md, sección 7).
//
// Cada algoritmo recibe un grafo ya validado y devuelve una SolucionAlgoritmo: la ruta y sus
// contadores. El envoltorio ejecutarAlgoritmo() es el único punto que mide el tiempo, aplica los
// límites, valida la ruta y calcula el costo con la función compartida, y devuelve un Resultado.

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "core/Modelo.h"

namespace routeopt {

// Por encima de estos tamaños el algoritmo no se ejecuta y devuelve LimiteExcedido.
constexpr std::size_t kMaxClientesBacktracking = 12;
constexpr std::size_t kMaxClientesHeldKarp = 20;

// Los cuatro algoritmos, en el orden en que se ejecutan y se muestran.
inline const std::vector<Algoritmo> kTodosLosAlgoritmos{Algoritmo::Backtracking, Algoritmo::HeldKarp,
                                                        Algoritmo::PrimDfs, Algoritmo::NearestNeighbor};

struct SolucionAlgoritmo {
    std::vector<int> ruta;                           // 0, clientes..., 0
    std::uint64_t operaciones = 0;                   // Consultas a la matriz de distancias.
    std::optional<std::uint64_t> estadosProcesados;  // Solo en los algoritmos exactos.
    std::size_t memoriaBytes = 0;                    // Estructuras principales del algoritmo.
};

// Exacto. Explora los órdenes de clientes con recursión y poda por costo parcial. O(n!) en tiempo.
SolucionAlgoritmo resolverBacktracking(const Grafo& grafo);

// Exacto. Programación dinámica sobre (subconjunto visitado, último cliente). O(n² · 2ⁿ) en tiempo
// y O(n · 2ⁿ) en memoria.
SolucionAlgoritmo resolverHeldKarp(const Grafo& grafo);

// Aproximación. MST con Prim y recorrido DFS en preorden. O(n²). Requiere una matriz simétrica;
// con desigualdad triangular garantiza un costo de como máximo 2 veces el óptimo.
SolucionAlgoritmo resolverPrimDfs(const Grafo& grafo);

// Heurística voraz. Siempre al cliente no visitado más cercano. O(n²). Sin garantía de calidad.
SolucionAlgoritmo resolverNearestNeighbor(const Grafo& grafo);

// Ejecuta el algoritmo indicado y arma el Resultado completo (estado, ruta, costo, métricas, mensaje).
Resultado ejecutarAlgoritmo(Algoritmo algoritmo, const Grafo& grafo);

}  // namespace routeopt
