// Held-Karp: programación dinámica sobre subconjuntos.
//
// Los clientes 1..n se representan con los bits 0..n-1 de una máscara.
//   costo[S][j] = costo mínimo de salir del almacén, visitar exactamente los clientes de S
//                 y terminar en el cliente j (j pertenece a S).
//   Caso base:   costo[{j}][j] = d(0, j).
//   Transición:  desde (S, j) se extiende a (S ∪ {k}, k) con costo[S][j] + d(j, k), para k fuera de S.
//   Respuesta:   min sobre j de costo[todos][j] + d(j, 0).
// La tabla predecesor guarda de qué cliente se llegó a cada estado para reconstruir la ruta.
//
// Las máscaras se recorren en orden creciente: S ∪ {k} siempre es mayor que S, así que cada estado
// está completo antes de extenderlo. Desempate: solo se reemplaza un valor ante una mejora estricta.

#include <algorithm>
#include <cstdint>
#include <limits>

#include "algorithms/Algoritmos.h"

namespace routeopt {

// Si alguien sube el límite de clientes, la compilación falla antes de que las estructuras se desborden.
static_assert(kMaxClientesHeldKarp <= 31, "Las máscaras de 32 bits admiten como máximo 31 clientes");
static_assert(kMaxClientesHeldKarp <= static_cast<std::size_t>(std::numeric_limits<std::int8_t>::max()),
              "La tabla de predecesores usa int8_t: el índice de cliente debe caber en 1 byte");

SolucionAlgoritmo resolverHeldKarp(const Grafo& grafo) {
    const auto& d = grafo.distancias;
    const std::size_t n = grafo.numClientes();
    const std::size_t numMascaras = std::size_t{1} << n;
    const std::uint32_t todos = static_cast<std::uint32_t>(numMascaras - 1);
    constexpr double kInfinito = std::numeric_limits<double>::infinity();

    // Tablas planas de numMascaras x n: el estado (S, j) está en la posición S * n + j.
    std::vector<double> costo(numMascaras * n, kInfinito);
    std::vector<std::int8_t> predecesor(numMascaras * n, -1);  // Cabe en int8_t (ver static_assert).
    const auto pos = [n](std::uint32_t mascara, std::size_t j) { return mascara * n + j; };

    std::uint64_t operaciones = 0;
    std::uint64_t estados = 0;

    for (std::size_t j = 0; j < n; ++j) {
        ++operaciones;
        costo[pos(std::uint32_t{1} << j, j)] = d[0][j + 1];
    }

    for (std::uint32_t mascara = 1; mascara <= todos; ++mascara) {
        for (std::size_t j = 0; j < n; ++j) {
            if (!(mascara & (std::uint32_t{1} << j))) {
                continue;  // El último cliente debe pertenecer al subconjunto.
            }
            ++estados;
            const double base = costo[pos(mascara, j)];
            for (std::size_t k = 0; k < n; ++k) {
                if (mascara & (std::uint32_t{1} << k)) {
                    continue;
                }
                ++operaciones;
                const std::uint32_t siguiente = mascara | (std::uint32_t{1} << k);
                const double candidato = base + d[j + 1][k + 1];
                if (candidato < costo[pos(siguiente, k)]) {
                    costo[pos(siguiente, k)] = candidato;
                    predecesor[pos(siguiente, k)] = static_cast<std::int8_t>(j);
                }
            }
        }
    }

    // Cerrar el ciclo volviendo al almacén.
    double mejorCosto = kInfinito;
    std::size_t ultimo = 0;
    for (std::size_t j = 0; j < n; ++j) {
        ++operaciones;
        const double total = costo[pos(todos, j)] + d[j + 1][0];
        if (total < mejorCosto) {
            mejorCosto = total;
            ultimo = j;
        }
    }

    // Reconstrucción hacia atrás: del último cliente al primero, siguiendo los predecesores.
    std::vector<int> ruta;
    ruta.reserve(n + 2);
    ruta.push_back(0);
    std::uint32_t mascara = todos;
    std::int8_t actual = static_cast<std::int8_t>(ultimo);
    while (actual >= 0) {
        const auto j = static_cast<std::size_t>(actual);
        ruta.push_back(static_cast<int>(j + 1));
        actual = predecesor[pos(mascara, j)];
        mascara &= ~(std::uint32_t{1} << j);
    }
    ruta.push_back(0);
    std::reverse(ruta.begin(), ruta.end());  // Queda 0, primer cliente, ..., último cliente, 0.

    SolucionAlgoritmo solucion;
    solucion.ruta = ruta;
    solucion.operaciones = operaciones;
    solucion.estadosProcesados = estados;
    solucion.memoriaBytes =
        costo.size() * sizeof(double) + predecesor.size() * sizeof(std::int8_t) + ruta.size() * sizeof(int);
    return solucion;
}

}  // namespace routeopt
