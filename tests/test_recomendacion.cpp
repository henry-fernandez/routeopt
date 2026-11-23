// Pruebas de la recomendación de algoritmo según el tamaño de la instancia y de la conversión de
// nombres de algoritmo.

#include <string>

#include "Comprobar.h"
#include "algorithms/Algoritmos.h"
#include "algorithms/Recomendacion.h"

using namespace routeopt;
using prueba::contiene;

namespace {

void probarTramos() {
    // Pequeña: hasta 10 clientes.
    for (const std::size_t clientes : {std::size_t{1}, std::size_t{5}, kMaxClientesPequena}) {
        const Recomendacion r = recomendarAlgoritmo(clientes);
        COMPROBAR(r.algoritmo == Algoritmo::Backtracking);
        COMPROBAR(r.categoria == "pequena");
        COMPROBAR(contiene(r.motivo, "Instancia pequeña (hasta 10 clientes)"));
    }

    // Mediana: de 11 a 20 clientes.
    for (const std::size_t clientes : {kMaxClientesPequena + 1, std::size_t{15}, kMaxClientesHeldKarp}) {
        const Recomendacion r = recomendarAlgoritmo(clientes);
        COMPROBAR(r.algoritmo == Algoritmo::HeldKarp);
        COMPROBAR(r.categoria == "mediana");
        COMPROBAR(contiene(r.motivo, "Instancia mediana (de 11 a 20 clientes)"));
    }

    // Grande: más de 20 clientes.
    for (const std::size_t clientes : {kMaxClientesHeldKarp + 1, std::size_t{1000}}) {
        const Recomendacion r = recomendarAlgoritmo(clientes);
        COMPROBAR(r.algoritmo == Algoritmo::NearestNeighbor);
        COMPROBAR(r.categoria == "grande");
        COMPROBAR(contiene(r.motivo, "Instancia grande (más de 20 clientes)"));
        COMPROBAR(contiene(r.motivo, "Prim + DFS"));  // La alternativa con garantía.
    }
}

void probarRecomendadoSeEjecuta() {
    // El algoritmo recomendado nunca supera su propio límite de clientes.
    COMPROBAR(kMaxClientesPequena <= kMaxClientesBacktracking);
    for (std::size_t clientes = 1; clientes <= 30; ++clientes) {
        const Algoritmo algoritmo = recomendarAlgoritmo(clientes).algoritmo;
        if (algoritmo == Algoritmo::Backtracking) {
            COMPROBAR(clientes <= kMaxClientesBacktracking);
        }
        if (algoritmo == Algoritmo::HeldKarp) {
            COMPROBAR(clientes <= kMaxClientesHeldKarp);
        }
    }
}

void probarNombresDeAlgoritmo() {
    COMPROBAR(algoritmoDesdeNombre("backtracking") == Algoritmo::Backtracking);
    COMPROBAR(algoritmoDesdeNombre("heldkarp") == Algoritmo::HeldKarp);
    COMPROBAR(algoritmoDesdeNombre("primdfs") == Algoritmo::PrimDfs);
    COMPROBAR(algoritmoDesdeNombre("nearest") == Algoritmo::NearestNeighbor);
    // Distingue mayúsculas, y "todos" y "recomendado" no son algoritmos.
    for (const char* nombre : {"HeldKarp", "todos", "recomendado", "dijkstra", ""}) {
        COMPROBAR(!algoritmoDesdeNombre(nombre).has_value());
    }
}

}  // namespace

int main() {
    probarTramos();
    probarRecomendadoSeEjecuta();
    probarNombresDeAlgoritmo();
    return prueba::terminarPruebas();
}
