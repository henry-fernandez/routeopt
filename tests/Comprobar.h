#pragma once

// Mini herramienta de pruebas propia (sin frameworks externos).
// Cada comprobación fallida se informa con archivo y línea, y la prueba continúa.
// Al final, terminarPruebas() devuelve 0 si todo pasó y 1 si algo falló (CTest usa ese código).

#include <iostream>

#include "core/Numerico.h"

namespace prueba {

inline int& fallos() {
    static int contador = 0;
    return contador;
}

inline int& comprobaciones() {
    static int contador = 0;
    return contador;
}

inline int terminarPruebas() {
    if (fallos() == 0) {
        std::cout << "OK: " << comprobaciones() << " comprobaciones\n";
        return 0;
    }
    std::cerr << "FALLARON " << fallos() << " de " << comprobaciones() << " comprobaciones\n";
    return 1;
}

}  // namespace prueba

#define COMPROBAR(condicion)                                                        \
    do {                                                                            \
        ++prueba::comprobaciones();                                                 \
        if (!(condicion)) {                                                         \
            ++prueba::fallos();                                                     \
            std::cerr << __FILE__ << ":" << __LINE__ << ": falló: " #condicion "\n"; \
        }                                                                           \
    } while (0)

#define COMPROBAR_CERCANO(obtenido, esperado)                                         \
    do {                                                                              \
        ++prueba::comprobaciones();                                                   \
        const double valorObtenido = (obtenido);                                      \
        const double valorEsperado = (esperado);                                      \
        if (!routeopt::casiIguales(valorObtenido, valorEsperado)) {                   \
            ++prueba::fallos();                                                       \
            std::cerr << __FILE__ << ":" << __LINE__ << ": falló: " #obtenido " = "   \
                      << valorObtenido << ", se esperaba " << valorEsperado << "\n";  \
        }                                                                             \
    } while (0)
