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

// Protección por si alguien sube el límite: la compilación falla si la máscara no tuviera un bit
// para cada cliente (64 bits en un sistema de 64 bits). Con 63 clientes como máximo, el índice de
// un cliente también cabe en int8_t, que llega hasta 127.
static_assert(kMaxClientesHeldKarp < sizeof(std::size_t) * 8, "La máscara necesita un bit por cliente");

SolucionAlgoritmo resolverHeldKarp(const Grafo& grafo) {
    const auto& d = grafo.distancias;
    const std::size_t n = grafo.numClientes();
    const std::size_t numMascaras = std::size_t{1} << n;
    const std::size_t todos = numMascaras - 1;  // Los n bits encendidos: todos los clientes visitados.
    constexpr double kInfinito = std::numeric_limits<double>::infinity();

    // bit(j) es una función local (lambda): devuelve la máscara que contiene solo al cliente j. Se usa
    // std::size_t{1} y no 1, porque un 1 de tipo int se desborda al desplazarlo 31 posiciones o más.
    const auto bit = [](std::size_t j) { return std::size_t{1} << j; };

    // Tablas planas de numMascaras x n: el estado (S, j) está en la posición S * n + j. Un solo bloque
    // ocupa menos memoria que un vector por cada máscara. pos() calcula esa posición; [n] le da acceso
    // al valor de n.
    std::vector<double> costo(numMascaras * n, kInfinito);
    // int8_t (1 byte) y no int (4 bytes): con 20 clientes ahorra unos 60 MB. -1 significa "sin predecesor".
    std::vector<std::int8_t> predecesor(numMascaras * n, -1);
    const auto pos = [n](std::size_t mascara, std::size_t j) { return mascara * n + j; };

    std::uint64_t operaciones = 0;
    std::uint64_t estados = 0;

    // Caso base: ir del almacén directamente a cada cliente.
    for (std::size_t j = 0; j < n; ++j) {
        ++operaciones;
        costo[pos(bit(j), j)] = d[0][j + 1];
    }

    // Transición: cada estado (S, j) se extiende con un cliente k que aún no está en S.
    for (std::size_t mascara = 1; mascara <= todos; ++mascara) {
        for (std::size_t j = 0; j < n; ++j) {
            if ((mascara & bit(j)) == 0) {
                continue;  // El último cliente debe pertenecer al subconjunto.
            }
            ++estados;
            const double base = costo[pos(mascara, j)];
            for (std::size_t k = 0; k < n; ++k) {
                if ((mascara & bit(k)) != 0) {
                    continue;  // k ya está en el subconjunto.
                }
                ++operaciones;
                const std::size_t siguiente = mascara | bit(k);  // Agregar k al subconjunto.
                const double candidato = base + d[j + 1][k + 1];
                if (candidato < costo[pos(siguiente, k)]) {
                    costo[pos(siguiente, k)] = candidato;
                    predecesor[pos(siguiente, k)] = static_cast<std::int8_t>(j);
                }
            }
        }
    }

    // Respuesta: cerrar el ciclo volviendo al almacén desde el mejor último cliente.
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
    std::size_t mascara = todos;
    int actual = static_cast<int>(ultimo);
    while (actual != -1) {  // -1: el primer cliente de la ruta no tiene predecesor.
        const auto j = static_cast<std::size_t>(actual);
        ruta.push_back(actual + 1);            // El bit j corresponde al vértice j + 1.
        actual = predecesor[pos(mascara, j)];
        mascara &= ~bit(j);                    // Quitar j del subconjunto.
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
