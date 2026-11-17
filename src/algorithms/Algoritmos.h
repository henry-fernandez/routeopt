#pragma once

// Algoritmos para el TSP con almacén fijo (ver docs/IMPLEMENTACION.md, sección 7).
//
// Cada algoritmo recibe un grafo ya validado y devuelve una SolucionAlgoritmo: la ruta y sus
// contadores. El envoltorio ejecutarAlgoritmo() es el único punto que aplica los límites, valida la
// ruta y calcula el costo con la función compartida, y devuelve un Resultado. El tiempo se mide con
// un cronómetro común a ejecutarAlgoritmo() y a medirTiempoMs().

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "core/Modelo.h"

namespace routeopt {

// Por encima de estos tamaños el algoritmo no se ejecuta y devuelve LimiteExcedido.
constexpr std::size_t kMaxClientesBacktracking = 12;
constexpr std::size_t kMaxClientesHeldKarp = 20;

// Los cuatro algoritmos, en el orden en que se ejecutan y se muestran. inline: una sola lista
// compartida aunque esté en la cabecera.
inline const std::vector<Algoritmo> kTodosLosAlgoritmos{Algoritmo::Backtracking, Algoritmo::HeldKarp,
                                                        Algoritmo::PrimDfs, Algoritmo::NearestNeighbor};

// Nombre de un algoritmo en la línea de comandos y en la API: backtracking, heldkarp, primdfs o
// nearest, en minúsculas. Devuelve nullopt si el nombre no corresponde a ninguno.
inline std::optional<Algoritmo> algoritmoDesdeNombre(const std::string& nombre) {
    if (nombre == "backtracking") return Algoritmo::Backtracking;
    if (nombre == "heldkarp") return Algoritmo::HeldKarp;
    if (nombre == "primdfs") return Algoritmo::PrimDfs;
    if (nombre == "nearest") return Algoritmo::NearestNeighbor;
    return std::nullopt;
}

struct SolucionAlgoritmo {
    std::vector<int> ruta;                           // Empieza y termina en el almacén (0).
    std::uint64_t operaciones = 0;                   // Consultas a la matriz de distancias.
    std::optional<std::uint64_t> estadosProcesados;  // Solo en los algoritmos exactos.
    std::size_t memoriaBytes = 0;                    // Estructuras principales del algoritmo.
};

// Solución exacta: prueba los órdenes de clientes con recursión y abandona las ramas que ya
// cuestan tanto como la mejor ruta encontrada. Tiempo O(n!).
SolucionAlgoritmo resolverBacktracking(const Grafo& grafo);

// Solución exacta por programación dinámica: cada estado es un par (clientes visitados, último
// cliente). Tiempo O(n² · 2ⁿ) y memoria O(n · 2ⁿ).
SolucionAlgoritmo resolverHeldKarp(const Grafo& grafo);

// Aproximación: construye el árbol de expansión mínima con Prim y visita sus vértices en preorden
// (DFS). Tiempo O(n²). Requiere una matriz simétrica; si además se cumple la desigualdad
// triangular, el costo es como máximo el doble del óptimo.
SolucionAlgoritmo resolverPrimDfs(const Grafo& grafo);

// Heurística voraz: desde cada posición va al cliente no visitado más cercano. Tiempo O(n²), sin
// garantía de calidad.
SolucionAlgoritmo resolverNearestNeighbor(const Grafo& grafo);

// Ejecuta el algoritmo indicado y arma el Resultado completo (estado, ruta, costo, métricas, mensaje).
Resultado ejecutarAlgoritmo(Algoritmo algoritmo, const Grafo& grafo);

// Vuelve a ejecutar el algoritmo y devuelve solo su tiempo en milisegundos, medido igual que en
// ejecutarAlgoritmo(). No valida el grafo, no aplica límites ni comprueba la simetría o la
// desigualdad triangular: solo debe llamarse después de que ejecutarAlgoritmo() haya terminado con
// estado Completado sobre el mismo grafo. Sirve para repetir mediciones sin repetir esas
// comprobaciones, que en instancias grandes cuestan mucho más que el propio algoritmo.
double medirTiempoMs(Algoritmo algoritmo, const Grafo& grafo);

}  // namespace routeopt
