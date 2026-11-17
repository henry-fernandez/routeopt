#include "experiments/Experimento.h"

#include <algorithm>
#include <exception>
#include <stdexcept>

#include "algorithms/Algoritmos.h"
#include "core/Numerico.h"

namespace routeopt {

namespace {

// Ejecuta el algoritmo `repeticiones` veces y deja en el registro la mediana del tiempo.
//
// Solo la primera ejecución pasa por ejecutarAlgoritmo(), que valida el grafo, aplica los límites
// y, en Prim + DFS, comprueba la simetría y la desigualdad triangular (O(V³)). Las demás solo
// repiten la medición con medirTiempoMs(): esas comprobaciones son propiedades de la instancia y
// su resultado no cambia entre repeticiones.
RegistroExperimento medir(const Instancia& instancia, Algoritmo algoritmo, std::size_t repeticiones) {
    RegistroExperimento registro;
    registro.instancia = instancia.id;
    registro.clientes = instancia.grafo.numClientes();
    registro.resultado = ejecutarAlgoritmo(algoritmo, instancia.grafo);
    if (!registro.resultado.metricas) {
        return registro;  // No se ejecutó (NoAplicable o LimiteExcedido): no hay tiempo que medir.
    }

    std::vector<double> tiempos{registro.resultado.metricas->tiempoMs};
    if (registro.resultado.estado == Estado::Completado) {
        try {
            for (std::size_t r = 1; r < repeticiones; ++r) {
                tiempos.push_back(medirTiempoMs(algoritmo, instancia.grafo));
            }
        } catch (const std::exception&) {
            // Una repetición falló (por ejemplo, sin memoria para la tabla de Held-Karp): se
            // conservan las mediciones que sí terminaron.
        }
    }
    registro.resultado.metricas->tiempoMs = mediana(tiempos);
    registro.repeticiones = tiempos.size();
    return registro;
}

bool esExacto(Algoritmo algoritmo) {
    return algoritmo == Algoritmo::Backtracking || algoritmo == Algoritmo::HeldKarp;
}

// Completa la referencia y la desviación de los registros de una misma instancia.
void calcularDesviaciones(std::vector<RegistroExperimento>& registros) {
    std::optional<double> optimo;       // Costo de un algoritmo exacto que terminó.
    std::optional<double> mejorCosto;   // Menor costo entre todos los que terminaron.
    for (const RegistroExperimento& registro : registros) {
        const Resultado& r = registro.resultado;
        if (!r.costoTotal) {
            continue;  // Solo los algoritmos que terminaron tienen costo.
        }
        if (esExacto(r.algoritmo)) {
            if (optimo && !casiIguales(*optimo, *r.costoTotal)) {
                throw std::runtime_error("Backtracking y Held-Karp no coinciden en la instancia '" +
                                         registro.instancia + "'");
            }
            optimo = *r.costoTotal;
        }
        if (!mejorCosto || *r.costoTotal < *mejorCosto) {
            mejorCosto = *r.costoTotal;
        }
    }

    std::string tipo;
    std::optional<double> referencia;
    if (optimo) {
        tipo = "optimo";
        referencia = optimo;
    } else if (mejorCosto) {
        tipo = "mejorConocida";
        referencia = mejorCosto;
    }

    for (RegistroExperimento& registro : registros) {
        registro.tipoReferencia = tipo;
        registro.costoReferencia = referencia;
        const std::optional<double>& costo = registro.resultado.costoTotal;
        if (!referencia || !costo || casiIguales(*referencia, 0.0)) {
            continue;  // Sin referencia, sin costo o con referencia 0: no hay porcentaje.
        }
        if (casiIguales(*costo, *referencia)) {
            registro.desviacionPct = 0.0;  // Evita restos de redondeo como 1e-14 %.
        } else {
            registro.desviacionPct = (*costo - *referencia) / *referencia * 100.0;
        }
    }
}

}  // namespace

double mediana(std::vector<double> valores) {
    if (valores.empty()) {
        throw std::invalid_argument("La mediana necesita al menos un valor");
    }
    // Se ordena una copia: el parámetro se recibe por valor, así la lista original no cambia.
    std::sort(valores.begin(), valores.end());
    const std::size_t mitad = valores.size() / 2;
    if (valores.size() % 2 == 1) {
        return valores[mitad];
    }
    return (valores[mitad - 1] + valores[mitad]) / 2.0;
}

std::vector<RegistroExperimento> ejecutarExperimento(const std::vector<Instancia>& instancias,
                                                     std::size_t repeticiones,
                                                     const std::vector<Algoritmo>& algoritmos) {
    if (repeticiones == 0) {
        throw std::invalid_argument("El experimento necesita al menos una repetición");
    }

    std::vector<RegistroExperimento> registros;
    for (const Instancia& instancia : instancias) {
        std::vector<RegistroExperimento> deLaInstancia;
        for (const Algoritmo algoritmo : algoritmos) {
            deLaInstancia.push_back(medir(instancia, algoritmo, repeticiones));
        }
        calcularDesviaciones(deLaInstancia);
        // Agrega los registros de esta instancia al final de la lista general.
        registros.insert(registros.end(), deLaInstancia.begin(), deLaInstancia.end());
    }
    return registros;
}

}  // namespace routeopt
