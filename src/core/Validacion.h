#pragma once

// Validación centralizada de grafos, instancias y rutas, y cálculo del costo de una ruta
// (ver docs/IMPLEMENTACION.md, sección 6).

#include <string>
#include <vector>

#include "core/Modelo.h"

namespace routeopt {

// Devuelven la lista de errores encontrados; una lista vacía significa que es válido.
// Se informan todos los errores, no solo el primero, para facilitar la corrección de los datos.
std::vector<std::string> validarGrafo(const Grafo& grafo);
std::vector<std::string> validarInstancia(const Instancia& instancia);

// Devuelve una cadena vacía si la ruta es válida para el grafo; si no, el motivo.
// Ruta válida: n + 2 elementos, empieza y termina en 0 y visita cada cliente 1..n exactamente una vez.
std::string validarRuta(const Grafo& grafo, const std::vector<int>& ruta);

// Suma de d[ruta[k]][ruta[k+1]] para todos los tramos, incluido el regreso al almacén.
// Única función de costo del sistema. Lanza std::out_of_range si la ruta usa índices inexistentes.
double calcularCostoRuta(const Grafo& grafo, const std::vector<int>& ruta);

}  // namespace routeopt
