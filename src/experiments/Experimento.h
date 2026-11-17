#pragma once

// Experimentos: ejecuta los cuatro algoritmos sobre varias instancias, repite las mediciones de
// tiempo y compara la calidad de cada ruta con una referencia (ver docs/IMPLEMENTACION.md,
// secciones 9 y 10).

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "algorithms/Algoritmos.h"  // Por kTodosLosAlgoritmos.
#include "core/Modelo.h"

namespace routeopt {

// Resultado de un algoritmo sobre una instancia dentro de un experimento.
struct RegistroExperimento {
    std::string instancia;
    std::size_t clientes = 0;
    Resultado resultado;            // Su tiempoMs es la mediana de las repeticiones.
    std::size_t repeticiones = 0;   // Mediciones de tiempo hechas (0 si el algoritmo no se ejecutó).
    std::string tipoReferencia;     // "optimo", "mejorConocida" o vacío si ningún algoritmo terminó.
    std::optional<double> costoReferencia;
    std::optional<double> desviacionPct;  // (costo - referencia) / referencia · 100.
};

// Mediana de una lista no vacía: el valor central, o el promedio de los dos centrales si la
// cantidad es par. A diferencia del promedio, no la distorsiona una medición aislada muy lenta.
double mediana(std::vector<double> valores);

// Ejecuta los algoritmos indicados (por defecto, los cuatro) sobre cada instancia, en el orden
// recibido. Cada algoritmo que se ejecuta se repite `repeticiones` veces y se guarda la mediana del
// tiempo; la ruta, el costo y las demás métricas no cambian entre repeticiones porque los
// algoritmos son deterministas.
//
// Referencia de cada instancia, entre los algoritmos indicados: el costo óptimo si Backtracking o
// Held-Karp terminó ("optimo"); si no, el menor costo encontrado ("mejorConocida"). La desviación
// no se calcula si la referencia es 0. Si Backtracking y Held-Karp terminan con costos distintos
// lanza std::runtime_error, porque indicaría un error en un algoritmo exacto.
std::vector<RegistroExperimento> ejecutarExperimento(const std::vector<Instancia>& instancias,
                                                     std::size_t repeticiones,
                                                     const std::vector<Algoritmo>& algoritmos = kTodosLosAlgoritmos);

}  // namespace routeopt
