#pragma once

// Mini herramienta de pruebas propia (sin frameworks externos).
// Cada comprobación fallida se informa con archivo y línea, y la prueba continúa.
// Al final, terminarPruebas() devuelve 0 si todo pasó y 1 si algo falló (CTest usa ese código).

#include <iostream>
#include <string>

#include "core/Numerico.h"

namespace prueba {

// Contadores compartidos. "inline" (C++17) permite definir una variable en una cabecera.
inline int fallos = 0;
inline int comprobaciones = 0;

inline int terminarPruebas() {
    if (fallos == 0) {
        std::cout << "OK: " << comprobaciones << " comprobaciones\n";
        return 0;
    }
    std::cerr << "FALLARON " << fallos << " de " << comprobaciones << " comprobaciones\n";
    return 1;
}

// true si `texto` contiene `fragmento`. Útil para revisar mensajes de error.
inline bool contiene(const std::string& texto, const std::string& fragmento) {
    return texto.find(fragmento) != std::string::npos;
}

}  // namespace prueba

// COMPROBAR es una macro y no una función porque necesita el archivo y la línea donde se usa
// (__FILE__, __LINE__) y el texto de la condición (#condicion la convierte en texto). El
// do { ... } while (0) hace que se comporte como una sola instrucción, incluso dentro de un if
// sin llaves.
#define COMPROBAR(condicion)                                                        \
    do {                                                                            \
        ++prueba::comprobaciones;                                                   \
        if (!(condicion)) {                                                         \
            ++prueba::fallos;                                                       \
            std::cerr << __FILE__ << ":" << __LINE__ << ": falló: " #condicion "\n"; \
        }                                                                           \
    } while (0)

// Como COMPROBAR, pero compara dos double con la tolerancia de casiIguales() y, si fallan,
// muestra los dos valores.
#define COMPROBAR_CERCANO(obtenido, esperado)                                         \
    do {                                                                              \
        ++prueba::comprobaciones;                                                     \
        const double valorObtenido = (obtenido);                                      \
        const double valorEsperado = (esperado);                                      \
        if (!routeopt::casiIguales(valorObtenido, valorEsperado)) {                   \
            ++prueba::fallos;                                                         \
            std::cerr << __FILE__ << ":" << __LINE__ << ": falló: " #obtenido " = "   \
                      << valorObtenido << ", se esperaba " << valorEsperado << "\n";  \
        }                                                                             \
    } while (0)
