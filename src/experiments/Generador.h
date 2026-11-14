#pragma once

// Generación de instancias cartesianas reproducibles (ver docs/IMPLEMENTACION.md, secciones 9 y 10).

#include <cstddef>
#include <cstdint>
#include <string>

#include "core/Modelo.h"

namespace routeopt {

// Almacén y `clientes` clientes con coordenadas enteras al azar en [0, 1000] x [0, 1000].
// La misma semilla produce siempre la misma instancia, en cualquier compilador.
// Requiere al menos un cliente; si no, lanza std::invalid_argument.
Instancia generarInstancia(std::size_t clientes, std::uint64_t semilla, const std::string& id);

}  // namespace routeopt
