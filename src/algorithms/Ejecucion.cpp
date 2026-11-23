// Envoltorio común de los algoritmos: único punto donde se aplican los límites, se mide el tiempo,
// se valida la ruta y se calcula su costo con la función compartida.
//
// medirTiempoMs() repite solo la medición, sin esas comprobaciones, para las repeticiones de los
// experimentos.

#include <chrono>
#include <exception>
#include <string>

#include "algorithms/Algoritmos.h"
#include "core/Grafo.h"
#include "core/Validacion.h"

namespace routeopt {

namespace {

Resultado sinEjecutar(Algoritmo algoritmo, Estado estado, const std::string& mensaje) {
    Resultado resultado;
    resultado.algoritmo = algoritmo;
    resultado.estado = estado;
    resultado.mensaje = mensaje;
    return resultado;  // Sin ruta, costo ni métricas: el algoritmo no llegó a ejecutarse.
}

Resultado limiteExcedido(Algoritmo algoritmo, std::size_t clientes, std::size_t maximo) {
    return sinEjecutar(algoritmo, Estado::LimiteExcedido,
                       "La instancia tiene " + std::to_string(clientes) + " clientes y el límite de " +
                           aTexto(algoritmo) + " es " + std::to_string(maximo));
}

// Ejecuta el algoritmo y deja en `tiempoMs` lo que tardó. Es el único cronómetro del sistema: solo
// la llamada al algoritmo queda dentro de la medición.
SolucionAlgoritmo resolverCronometrado(Algoritmo algoritmo, const Grafo& grafo, double& tiempoMs) {
    SolucionAlgoritmo solucion;
    const auto inicio = std::chrono::steady_clock::now();
    switch (algoritmo) {
        case Algoritmo::Backtracking:
            solucion = resolverBacktracking(grafo);
            break;
        case Algoritmo::HeldKarp:
            solucion = resolverHeldKarp(grafo);
            break;
        case Algoritmo::PrimDfs:
            solucion = resolverPrimDfs(grafo);
            break;
        case Algoritmo::NearestNeighbor:
            solucion = resolverNearestNeighbor(grafo);
            break;
    }
    const auto fin = std::chrono::steady_clock::now();
    // Diferencia entre los dos instantes, en milisegundos con decimales.
    tiempoMs = std::chrono::duration<double, std::milli>(fin - inicio).count();
    return solucion;
}

}  // namespace

double medirTiempoMs(Algoritmo algoritmo, const Grafo& grafo) {
    double tiempoMs = 0.0;
    resolverCronometrado(algoritmo, grafo, tiempoMs);
    return tiempoMs;
}

Resultado ejecutarAlgoritmo(Algoritmo algoritmo, const Grafo& grafo) {
    // Normalmente la carga de la instancia ya validó el grafo; se repite por si llega por otra vía
    // (las pruebas o la API).
    const std::vector<std::string> errores = validarGrafo(grafo);
    if (!errores.empty()) {
        return sinEjecutar(algoritmo, Estado::Error, "Grafo inválido: " + errores.front());
    }

    // Por encima de su límite de clientes, los algoritmos exactos no se ejecutan.
    const std::size_t n = grafo.numClientes();
    if (algoritmo == Algoritmo::Backtracking && n > kMaxClientesBacktracking) {
        return limiteExcedido(algoritmo, n, kMaxClientesBacktracking);
    }
    if (algoritmo == Algoritmo::HeldKarp && n > kMaxClientesHeldKarp) {
        return limiteExcedido(algoritmo, n, kMaxClientesHeldKarp);
    }

    // Prim + DFS: la simetría y la desigualdad triangular se comprueban antes de medir el tiempo,
    // porque son propiedades de la instancia y no parte del algoritmo.
    std::string mensajeGarantia;
    if (algoritmo == Algoritmo::PrimDfs) {
        if (!esSimetrica(grafo)) {
            return sinEjecutar(algoritmo, Estado::NoAplicable,
                               "La matriz es asimétrica: Prim + DFS requiere distancias simétricas "
                               "(un árbol de expansión mínima se define sobre un grafo no dirigido)");
        }
        if (cumpleDesigualdadTriangular(grafo)) {
            mensajeGarantia = "Se cumple la desigualdad triangular: el costo es como máximo 2 veces el óptimo";
        } else {
            mensajeGarantia = "No se cumple la desigualdad triangular: sin garantía de aproximación";
        }
    }

    SolucionAlgoritmo solucion;
    double tiempoMs = 0.0;
    try {
        solucion = resolverCronometrado(algoritmo, grafo, tiempoMs);
    } catch (const std::exception& error) {
        // Por ejemplo, falta de memoria en una tabla de Held-Karp muy grande.
        return sinEjecutar(algoritmo, Estado::Error, std::string("Fallo durante la ejecución: ") + error.what());
    }

    Resultado resultado;
    resultado.algoritmo = algoritmo;
    Metricas metricas;
    metricas.tiempoMs = tiempoMs;
    metricas.memoriaBytes = solucion.memoriaBytes;
    metricas.operaciones = solucion.operaciones;
    metricas.estadosProcesados = solucion.estadosProcesados;
    resultado.metricas = metricas;

    // Ninguna ruta se acepta sin validarla, y su costo siempre sale de la función compartida.
    const std::string motivo = validarRuta(grafo, solucion.ruta);
    if (!motivo.empty()) {
        resultado.estado = Estado::Error;
        resultado.mensaje = "El algoritmo produjo una ruta inválida: " + motivo;
        return resultado;
    }
    resultado.estado = Estado::Completado;
    resultado.ruta = solucion.ruta;
    resultado.costoTotal = calcularCostoRuta(grafo, solucion.ruta);
    resultado.mensaje = mensajeGarantia;  // Vacío salvo en Prim + DFS.
    return resultado;
}

}  // namespace routeopt
