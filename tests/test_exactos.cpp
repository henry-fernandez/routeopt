// Pruebas de los algoritmos exactos (Backtracking y Held-Karp) y del envoltorio ejecutarAlgoritmo.
//
// La referencia independiente es una fuerza bruta con std::next_permutation, que prueba todos los
// órdenes posibles de clientes sin podas ni programación dinámica.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <random>
#include <string>
#include <vector>

#include "Comprobar.h"
#include "algorithms/Algoritmos.h"
#include "core/Grafo.h"
#include "core/Modelo.h"
#include "core/Validacion.h"
#include "io/JsonInstancia.h"

using namespace routeopt;

namespace {

const std::string kDirInstancias = std::string(ROUTEOPT_DIR_FUENTE) + "/data/instancias/";

// Matriz aleatoria reproducible. Simétrica: euclidiana sobre coordenadas enteras en [0, 1000].
// Asimétrica: enteros independientes en [1, 100] para cada par (i, j).
Grafo grafoAleatorio(std::size_t n, std::uint64_t semilla, bool simetrico) {
    std::mt19937_64 generador(semilla);
    Grafo grafo;
    if (simetrico) {
        std::vector<Ubicacion> ubicaciones;
        for (std::size_t i = 0; i <= n; ++i) {
            const auto x = static_cast<double>(generador() % 1001);
            const auto y = static_cast<double>(generador() % 1001);
            ubicaciones.push_back({"U" + std::to_string(i), "U", Coordenadas{x, y}});
        }
        grafo.distancias = construirMatrizEuclidiana(ubicaciones);
    } else {
        grafo.distancias.assign(n + 1, std::vector<double>(n + 1, 0.0));
        for (std::size_t i = 0; i <= n; ++i) {
            for (std::size_t j = 0; j <= n; ++j) {
                if (i != j) {
                    grafo.distancias[i][j] = static_cast<double>(1 + generador() % 100);
                }
            }
        }
    }
    return grafo;
}

double costoFuerzaBruta(const Grafo& grafo) {
    std::vector<int> clientes;
    for (std::size_t c = 1; c <= grafo.numClientes(); ++c) {
        clientes.push_back(static_cast<int>(c));
    }
    double mejor = INFINITY;
    do {
        std::vector<int> ruta{0};
        ruta.insert(ruta.end(), clientes.begin(), clientes.end());
        ruta.push_back(0);
        mejor = std::min(mejor, calcularCostoRuta(grafo, ruta));
    } while (std::next_permutation(clientes.begin(), clientes.end()));
    return mejor;
}

// Comprueba lo que todo resultado completado debe cumplir y devuelve su costo.
double costoVerificado(const Resultado& r, const Grafo& grafo) {
    COMPROBAR(r.estado == Estado::Completado);
    COMPROBAR(r.mensaje.empty());
    COMPROBAR(r.metricas.has_value());
    COMPROBAR(r.costoTotal.has_value());
    COMPROBAR(validarRuta(grafo, r.ruta).empty());
    if (!r.costoTotal) {
        return INFINITY;
    }
    COMPROBAR_CERCANO(*r.costoTotal, calcularCostoRuta(grafo, r.ruta));
    return *r.costoTotal;
}

void probarEjemploN3() {
    const Grafo grafo = cargarInstancia(kDirInstancias + "ejemplo_n3.json").grafo;
    const double optimo = std::sqrt(60.25) + std::sqrt(58.25) + std::sqrt(106.0) + 5.0;  // ≈ 30.6899

    for (const Algoritmo algoritmo : {Algoritmo::Backtracking, Algoritmo::HeldKarp}) {
        const Resultado r = ejecutarAlgoritmo(algoritmo, grafo);
        COMPROBAR_CERCANO(costoVerificado(r, grafo), optimo);
        // La ruta óptima o su recorrido inverso (mismo costo en una matriz simétrica).
        const std::vector<int> ida{0, 1, 3, 2, 0};
        const std::vector<int> vuelta{0, 2, 3, 1, 0};
        COMPROBAR(r.ruta == ida || r.ruta == vuelta);
    }

    // Held-Karp procesa exactamente n · 2^(n-1) estados (subconjunto, último cliente): 3 · 4 = 12.
    const Resultado hk = ejecutarAlgoritmo(Algoritmo::HeldKarp, grafo);
    COMPROBAR(hk.metricas && hk.metricas->estadosProcesados == 12u);
}

void probarAsimetricaN4() {
    const Grafo grafo = cargarInstancia(kDirInstancias + "asimetrica_n4.json").grafo;
    const double optimo = costoFuerzaBruta(grafo);
    const Resultado bt = ejecutarAlgoritmo(Algoritmo::Backtracking, grafo);
    const Resultado hk = ejecutarAlgoritmo(Algoritmo::HeldKarp, grafo);
    COMPROBAR(costoVerificado(bt, grafo) == optimo);  // Enteros: igualdad exacta.
    COMPROBAR(costoVerificado(hk, grafo) == optimo);
}

// Backtracking y Held-Karp deben coincidir en el costo óptimo (no necesariamente en la ruta:
// puede haber varias rutas óptimas). Para n <= 8 se confirma además con la fuerza bruta.
void probarCoincidenciaAleatoria() {
    int instanciasComparadas = 0;
    for (const bool simetrico : {true, false}) {
        for (std::size_t n = 1; n <= 10; ++n) {
            for (std::uint64_t semilla = 1; semilla <= 3; ++semilla) {
                const Grafo grafo = grafoAleatorio(n, semilla, simetrico);
                const double costoBt = costoVerificado(ejecutarAlgoritmo(Algoritmo::Backtracking, grafo), grafo);
                const double costoHk = costoVerificado(ejecutarAlgoritmo(Algoritmo::HeldKarp, grafo), grafo);
                COMPROBAR_CERCANO(costoBt, costoHk);
                if (n <= 8) {
                    COMPROBAR_CERCANO(costoHk, costoFuerzaBruta(grafo));
                }
                ++instanciasComparadas;
            }
        }
    }
    COMPROBAR(instanciasComparadas == 60);

    // Justo en el límite de Backtracking (12 clientes) ambos siguen coincidiendo.
    const Grafo grande = grafoAleatorio(kMaxClientesBacktracking, 7, true);
    COMPROBAR_CERCANO(costoVerificado(ejecutarAlgoritmo(Algoritmo::Backtracking, grande), grande),
                      costoVerificado(ejecutarAlgoritmo(Algoritmo::HeldKarp, grande), grande));
}

void probarMetricas() {
    for (std::size_t n = 1; n <= 9; ++n) {
        const Grafo grafo = grafoAleatorio(n, 11, true);
        const Resultado hk = ejecutarAlgoritmo(Algoritmo::HeldKarp, grafo);
        const std::size_t mascaras = std::size_t{1} << n;
        COMPROBAR(hk.metricas->estadosProcesados == n * (mascaras / 2));
        // Tabla de costos (double) + tabla de predecesores (1 byte) + ruta.
        COMPROBAR(hk.metricas->memoriaBytes == mascaras * n * (sizeof(double) + 1) + (n + 2) * sizeof(int));
        COMPROBAR(hk.metricas->operaciones > 0);
        COMPROBAR(hk.metricas->tiempoMs >= 0.0);
    }

    // La poda reduce los nodos explorados frente al árbol completo de órdenes posibles,
    // que tiene 1 + n + n(n-1) + ... + n! nodos.
    const std::size_t n = 9;
    std::uint64_t nodosArbolCompleto = 1;
    std::uint64_t nivel = 1;
    for (std::size_t k = 0; k < n; ++k) {
        nivel *= n - k;
        nodosArbolCompleto += nivel;
    }
    const Resultado bt = ejecutarAlgoritmo(Algoritmo::Backtracking, grafoAleatorio(n, 5, true));
    COMPROBAR(bt.metricas->estadosProcesados.has_value());
    COMPROBAR(*bt.metricas->estadosProcesados < nodosArbolCompleto);
    COMPROBAR(bt.metricas->memoriaBytes > 0);
}

void probarLimitesYErrores() {
    const Resultado bt = ejecutarAlgoritmo(Algoritmo::Backtracking, grafoAleatorio(kMaxClientesBacktracking + 1, 1, true));
    COMPROBAR(bt.estado == Estado::LimiteExcedido);
    COMPROBAR(bt.ruta.empty());
    COMPROBAR(!bt.costoTotal);
    COMPROBAR(!bt.metricas);  // No se ejecutó: no hay métricas que informar.
    COMPROBAR(bt.mensaje.find("13 clientes") != std::string::npos);

    const Resultado hk = ejecutarAlgoritmo(Algoritmo::HeldKarp, grafoAleatorio(kMaxClientesHeldKarp + 1, 1, true));
    COMPROBAR(hk.estado == Estado::LimiteExcedido);
    COMPROBAR(!hk.metricas);

    // Un grafo inválido no llega a los algoritmos.
    Grafo invalido;
    invalido.distancias = {{0.0, -1.0}, {1.0, 0.0}};
    const Resultado error = ejecutarAlgoritmo(Algoritmo::HeldKarp, invalido);
    COMPROBAR(error.estado == Estado::Error);
    COMPROBAR(!error.metricas);
    COMPROBAR(error.mensaje.find("Grafo inválido") != std::string::npos);
}

void probarCasosBorde() {
    // Un solo cliente: la única ruta posible es 0 -> 1 -> 0.
    Grafo unCliente;
    unCliente.distancias = {{0.0, 4.0}, {6.0, 0.0}};
    for (const Algoritmo algoritmo : {Algoritmo::Backtracking, Algoritmo::HeldKarp}) {
        const Resultado r = ejecutarAlgoritmo(algoritmo, unCliente);
        COMPROBAR(costoVerificado(r, unCliente) == 10.0);
        COMPROBAR(r.ruta == std::vector<int>({0, 1, 0}));
    }

    // Todas las distancias iguales: todas las rutas empatan. Backtracking conserva la primera
    // encontrada, que recorre los clientes en orden creciente.
    Grafo empate;
    empate.distancias.assign(7, std::vector<double>(7, 1.0));
    for (std::size_t i = 0; i < 7; ++i) {
        empate.distancias[i][i] = 0.0;
    }
    const Resultado bt = ejecutarAlgoritmo(Algoritmo::Backtracking, empate);
    COMPROBAR(costoVerificado(bt, empate) == 7.0);
    COMPROBAR(bt.ruta == std::vector<int>({0, 1, 2, 3, 4, 5, 6, 0}));
    COMPROBAR(costoVerificado(ejecutarAlgoritmo(Algoritmo::HeldKarp, empate), empate) == 7.0);

    // Distancias cero entre ubicaciones distintas también son válidas. Aquí 0 -> 1 -> 2 -> 0 cuesta 0
    // y el sentido inverso cuesta 15: los dos algoritmos deben elegir el sentido correcto.
    Grafo ceros;
    ceros.distancias = {{0.0, 0.0, 5.0}, {5.0, 0.0, 0.0}, {0.0, 5.0, 0.0}};
    for (const Algoritmo algoritmo : {Algoritmo::Backtracking, Algoritmo::HeldKarp}) {
        const Resultado r = ejecutarAlgoritmo(algoritmo, ceros);
        COMPROBAR(costoVerificado(r, ceros) == 0.0);
        COMPROBAR(r.ruta == std::vector<int>({0, 1, 2, 0}));
    }
}

void probarDeterminismo() {
    const Grafo grafo = grafoAleatorio(9, 3, true);
    for (const Algoritmo algoritmo : {Algoritmo::Backtracking, Algoritmo::HeldKarp}) {
        const Resultado primera = ejecutarAlgoritmo(algoritmo, grafo);
        const Resultado segunda = ejecutarAlgoritmo(algoritmo, grafo);
        COMPROBAR(primera.ruta == segunda.ruta);
        COMPROBAR(primera.costoTotal == segunda.costoTotal);
        COMPROBAR(primera.metricas->operaciones == segunda.metricas->operaciones);
        COMPROBAR(primera.metricas->estadosProcesados == segunda.metricas->estadosProcesados);
    }
}

}  // namespace

int main() {
    probarEjemploN3();
    probarAsimetricaN4();
    probarCoincidenciaAleatoria();
    probarMetricas();
    probarLimitesYErrores();
    probarCasosBorde();
    probarDeterminismo();
    return prueba::terminarPruebas();
}
