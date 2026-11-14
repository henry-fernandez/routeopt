// Pruebas de los algoritmos aproximados: Prim + DFS y Nearest Neighbor.
//
// La referencia del óptimo es Held-Karp, ya verificado contra fuerza bruta en test_exactos.

#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include "Comprobar.h"
#include "GrafosAleatorios.h"
#include "algorithms/Algoritmos.h"
#include "core/Grafo.h"
#include "core/Modelo.h"
#include "core/Numerico.h"
#include "core/Validacion.h"
#include "io/JsonInstancia.h"

using namespace routeopt;
using prueba::grafoAleatorio;

namespace {

const std::string kDirInstancias = std::string(ROUTEOPT_DIR_FUENTE) + "/data/instancias/";

bool contiene(const std::string& texto, const std::string& fragmento) {
    return texto.find(fragmento) != std::string::npos;
}

// Comprueba lo que todo resultado completado debe cumplir y devuelve su costo.
double costoVerificado(const Resultado& r, const Grafo& grafo) {
    COMPROBAR(r.estado == Estado::Completado);
    COMPROBAR(r.metricas.has_value());
    COMPROBAR(r.costoTotal.has_value());
    COMPROBAR(validarRuta(grafo, r.ruta).empty());
    if (!r.costoTotal || !r.metricas) {
        return INFINITY;
    }
    COMPROBAR_CERCANO(*r.costoTotal, calcularCostoRuta(grafo, r.ruta));
    COMPROBAR(!r.metricas->estadosProcesados);  // Los aproximados no informan estados.
    COMPROBAR(r.metricas->memoriaBytes > 0);
    return *r.costoTotal;
}

double costoOptimo(const Grafo& grafo) {
    return *ejecutarAlgoritmo(Algoritmo::HeldKarp, grafo).costoTotal;
}

void probarEjemploN3() {
    // MST desde el almacén: 0-2 (5), 0-3 (6.08), 3-1 (7.63). Preorden: 0, 2, 3, 1.
    // Nearest Neighbor: 0 -> 2 (5) -> 3 (10.30) -> 1 (7.63) -> 0. En este caso ambos hallan el óptimo.
    const Grafo grafo = cargarInstancia(kDirInstancias + "ejemplo_n3.json").grafo;
    const double optimo = costoOptimo(grafo);

    const Resultado prim = ejecutarAlgoritmo(Algoritmo::PrimDfs, grafo);
    COMPROBAR_CERCANO(costoVerificado(prim, grafo), optimo);
    COMPROBAR(prim.ruta == std::vector<int>({0, 2, 3, 1, 0}));
    COMPROBAR(contiene(prim.mensaje, "como máximo 2 veces el óptimo"));

    const Resultado nn = ejecutarAlgoritmo(Algoritmo::NearestNeighbor, grafo);
    COMPROBAR_CERCANO(costoVerificado(nn, grafo), optimo);
    COMPROBAR(nn.ruta == std::vector<int>({0, 2, 3, 1, 0}));
    COMPROBAR(nn.mensaje.empty());
}

void probarAsimetrica() {
    const Grafo grafo = cargarInstancia(kDirInstancias + "asimetrica_n4.json").grafo;

    // Prim + DFS no se aplica a matrices asimétricas.
    const Resultado prim = ejecutarAlgoritmo(Algoritmo::PrimDfs, grafo);
    COMPROBAR(prim.estado == Estado::NoAplicable);
    COMPROBAR(prim.ruta.empty());
    COMPROBAR(!prim.costoTotal);
    COMPROBAR(!prim.metricas);
    COMPROBAR(contiene(prim.mensaje, "asimétrica"));

    // Nearest Neighbor sí, siguiendo el sentido del viaje:
    // 0 -> 4 (3) -> 3 (3) -> 2 (5) -> 1 (3) -> 0 (5) = 19.
    const Resultado nn = ejecutarAlgoritmo(Algoritmo::NearestNeighbor, grafo);
    COMPROBAR(costoVerificado(nn, grafo) == 19.0);
    COMPROBAR(nn.ruta == std::vector<int>({0, 4, 3, 2, 1, 0}));
    COMPROBAR(nn.costoTotal >= costoOptimo(grafo));
}

// En instancias euclidianas (métricas) Prim + DFS respeta la garantía de factor 2, y ningún
// aproximado puede ser mejor que el óptimo.
void probarCalidadAleatoria() {
    int instancias = 0;
    for (std::size_t n = 1; n <= 12; ++n) {
        for (std::uint64_t semilla = 1; semilla <= 5; ++semilla) {
            const Grafo grafo = grafoAleatorio(n, semilla, true);
            const double optimo = costoOptimo(grafo);

            const Resultado prim = ejecutarAlgoritmo(Algoritmo::PrimDfs, grafo);
            const double costoPrim = costoVerificado(prim, grafo);
            COMPROBAR(menorOIgual(optimo, costoPrim));
            COMPROBAR(menorOIgual(costoPrim, 2.0 * optimo));
            COMPROBAR(contiene(prim.mensaje, "como máximo 2 veces"));

            COMPROBAR(menorOIgual(optimo, costoVerificado(ejecutarAlgoritmo(Algoritmo::NearestNeighbor, grafo), grafo)));
            ++instancias;
        }
    }
    COMPROBAR(instancias == 60);

    // Asimétricas: Prim + DFS no aplica y Nearest Neighbor sigue produciendo rutas válidas.
    // Con pocos clientes el azar puede generar una matriz simétrica (con n = 1 y semilla 3 sale
    // [[0, 68], [68, 0]]); en ese caso Prim + DFS sí debe ejecutarse.
    int asimetricas = 0;
    for (std::size_t n = 1; n <= 10; ++n) {
        const Grafo grafo = grafoAleatorio(n, 3, false);
        const Estado esperado = esSimetrica(grafo) ? Estado::Completado : Estado::NoAplicable;
        COMPROBAR(ejecutarAlgoritmo(Algoritmo::PrimDfs, grafo).estado == esperado);
        asimetricas += esSimetrica(grafo) ? 0 : 1;
        COMPROBAR(menorOIgual(costoOptimo(grafo),
                              costoVerificado(ejecutarAlgoritmo(Algoritmo::NearestNeighbor, grafo), grafo)));
    }
    COMPROBAR(asimetricas >= 9);  // La prueba sigue cubriendo de verdad el caso asimétrico.
}

void probarSinDesigualdadTriangular() {
    // Simétrica pero no métrica: ir de 0 a 2 directo (10) cuesta más que pasar por 1 (1 + 1).
    Grafo noMetrico;
    noMetrico.distancias = {
        {0.0, 1.0, 10.0},
        {1.0, 0.0, 1.0},
        {10.0, 1.0, 0.0},
    };
    const Resultado prim = ejecutarAlgoritmo(Algoritmo::PrimDfs, noMetrico);
    costoVerificado(prim, noMetrico);
    COMPROBAR(contiene(prim.mensaje, "sin garantía"));

    // Diferencias solo por redondeo cuentan como simétricas: Prim + DFS sí se aplica.
    Grafo casiSimetrico;
    casiSimetrico.distancias = {{0.0, 0.1 + 0.2}, {0.3, 0.0}};
    COMPROBAR(ejecutarAlgoritmo(Algoritmo::PrimDfs, casiSimetrico).estado == Estado::Completado);
}

void probarDesempatesYCasosBorde() {
    // Todas las distancias iguales: ambos recorren los clientes en orden creciente.
    // (En Prim todos quedan colgando del almacén, porque una clave igual no reemplaza a la anterior.)
    Grafo empate;
    empate.distancias.assign(7, std::vector<double>(7, 1.0));
    for (std::size_t i = 0; i < 7; ++i) {
        empate.distancias[i][i] = 0.0;
    }
    const std::vector<int> enOrden{0, 1, 2, 3, 4, 5, 6, 0};
    COMPROBAR(ejecutarAlgoritmo(Algoritmo::PrimDfs, empate).ruta == enOrden);
    COMPROBAR(ejecutarAlgoritmo(Algoritmo::NearestNeighbor, empate).ruta == enOrden);

    // Nearest Neighbor: desde el almacén, los clientes 2 y 3 empatan en 1; gana el 2 (menor índice).
    Grafo empateNn;
    empateNn.distancias = {
        {0.0, 5.0, 1.0, 1.0},
        {5.0, 0.0, 2.0, 2.0},
        {1.0, 2.0, 0.0, 3.0},
        {1.0, 2.0, 3.0, 0.0},
    };
    COMPROBAR(ejecutarAlgoritmo(Algoritmo::NearestNeighbor, empateNn).ruta == std::vector<int>({0, 2, 1, 3, 0}));

    // Un solo cliente.
    Grafo unCliente;
    unCliente.distancias = {{0.0, 4.0}, {4.0, 0.0}};
    for (const Algoritmo algoritmo : {Algoritmo::PrimDfs, Algoritmo::NearestNeighbor}) {
        const Resultado r = ejecutarAlgoritmo(algoritmo, unCliente);
        COMPROBAR(costoVerificado(r, unCliente) == 8.0);
        COMPROBAR(r.ruta == std::vector<int>({0, 1, 0}));
    }
}

void probarMetricasYDeterminismo() {
    // Ambos consultan la matriz n(n+1)/2 veces:
    //   Prim: al agregar cada vértice revisa los que siguen fuera del árbol: n + (n-1) + ... + 1.
    //   Nearest Neighbor: en cada paso revisa los clientes no visitados: n + (n-1) + ... + 1.
    for (std::size_t n = 1; n <= 15; ++n) {
        const Grafo grafo = grafoAleatorio(n, 9, true);
        const std::uint64_t esperado = n * (n + 1) / 2;
        COMPROBAR(ejecutarAlgoritmo(Algoritmo::PrimDfs, grafo).metricas->operaciones == esperado);
        COMPROBAR(ejecutarAlgoritmo(Algoritmo::NearestNeighbor, grafo).metricas->operaciones == esperado);
    }

    // Sin límite de tamaño: funcionan donde los exactos ya no se ejecutan.
    const Grafo grande = grafoAleatorio(200, 4, true);
    COMPROBAR(ejecutarAlgoritmo(Algoritmo::HeldKarp, grande).estado == Estado::LimiteExcedido);
    costoVerificado(ejecutarAlgoritmo(Algoritmo::PrimDfs, grande), grande);
    costoVerificado(ejecutarAlgoritmo(Algoritmo::NearestNeighbor, grande), grande);

    for (const Algoritmo algoritmo : {Algoritmo::PrimDfs, Algoritmo::NearestNeighbor}) {
        const Resultado primera = ejecutarAlgoritmo(algoritmo, grande);
        const Resultado segunda = ejecutarAlgoritmo(algoritmo, grande);
        COMPROBAR(primera.ruta == segunda.ruta);
        COMPROBAR(primera.costoTotal == segunda.costoTotal);
    }
}

}  // namespace

int main() {
    probarEjemploN3();
    probarAsimetrica();
    probarCalidadAleatoria();
    probarSinDesigualdadTriangular();
    probarDesempatesYCasosBorde();
    probarMetricasYDeterminismo();
    return prueba::terminarPruebas();
}
