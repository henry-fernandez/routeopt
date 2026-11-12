#pragma once

// Comparaciones numéricas con tolerancia (ver docs/IMPLEMENTACION.md, sección 6).
// Los double acumulan pequeños errores de redondeo, por eso no se compara con ==.

namespace routeopt {

constexpr double kToleranciaRelativa = 1e-9;

// a y b son iguales si |a - b| <= 1e-9 * max(1, |a|, |b|).
bool casiIguales(double a, double b);

// a <= b, aceptando como iguales los valores que difieren solo por redondeo.
bool menorOIgual(double a, double b);

}  // namespace routeopt
