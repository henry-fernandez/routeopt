#include "experiments/Generador.h"

#include <random>
#include <stdexcept>

#include "core/Grafo.h"

namespace routeopt {

Instancia generarInstancia(std::size_t clientes, std::uint64_t semilla, const std::string& id) {
    if (clientes == 0) {
        throw std::invalid_argument("La instancia debe tener al menos un cliente");
    }

    // mt19937_64 produce la misma secuencia en todos los compiladores (el estándar la define).
    // Por eso se usa el resto de dividir entre 1001 y no uniform_int_distribution, cuyo resultado
    // puede variar entre bibliotecas.
    std::mt19937_64 generador(semilla);

    Instancia instancia;
    instancia.id = id;
    instancia.unidadDistancia = "unidades";
    instancia.tipoCoordenadas = TipoCoordenadas::Cartesianas;
    instancia.semilla = semilla;

    for (std::size_t i = 0; i <= clientes; ++i) {
        Ubicacion ubicacion;
        if (i == 0) {
            ubicacion.id = "ALM";
            ubicacion.nombre = "Almacén central";
        } else {
            ubicacion.id = "C" + std::to_string(i);
            ubicacion.nombre = "Cliente " + std::to_string(i);
        }
        const auto x = static_cast<double>(generador() % 1001);
        const auto y = static_cast<double>(generador() % 1001);
        ubicacion.coordenadas = Coordenadas{x, y};
        instancia.ubicaciones.push_back(ubicacion);
    }

    instancia.grafo.distancias = construirMatrizEuclidiana(instancia.ubicaciones);
    return instancia;
}

}  // namespace routeopt
