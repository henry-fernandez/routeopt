#include "core/Numerico.h"

#include <algorithm>
#include <cmath>

namespace routeopt {

bool casiIguales(double a, double b) {
    const double escala = std::max({1.0, std::fabs(a), std::fabs(b)});  // El mayor de los tres.
    return std::fabs(a - b) <= kToleranciaRelativa * escala;
}

bool menorOIgual(double a, double b) {
    return a <= b || casiIguales(a, b);
}

}  // namespace routeopt
