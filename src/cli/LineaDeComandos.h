#pragma once

// Interfaz de línea de comandos de routeopt (ver docs/IMPLEMENTACION.md, sección 9).
//
// Vive en la biblioteca, separada de main.cpp, para poder probarla directamente: recibe los
// argumentos y los flujos de salida en lugar de usar argv, std::cout y std::cerr.

#include <iosfwd>
#include <string>
#include <vector>

namespace routeopt {

// Códigos de salida del programa.
constexpr int kSalidaExito = 0;
constexpr int kSalidaError = 1;           // Archivo ilegible, instancia inválida o algoritmo con estado Error.
constexpr int kSalidaUsoIncorrecto = 2;   // Argumentos incorrectos.

// argumentos: lo escrito después del nombre del programa, por ejemplo {"resolver", "a.json"}.
// Nunca lanza excepciones: todo error se informa en `errores` y se refleja en el código devuelto.
int ejecutarLineaDeComandos(const std::vector<std::string>& argumentos, std::ostream& salida,
                            std::ostream& errores);

}  // namespace routeopt
