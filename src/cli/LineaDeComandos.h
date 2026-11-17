#pragma once

// Interfaz de línea de comandos de routeopt (ver docs/IMPLEMENTACION.md, sección 9).
//
// Vive en la biblioteca, separada de main.cpp, para poder probarla directamente: recibe los
// argumentos y los flujos de salida en lugar de usar argv, std::cout y std::cerr.

#include <iosfwd>
#include <string>
#include <vector>

namespace routeopt {

// Códigos de salida del programa:
//   0: ejecución correcta (NoAplicable y LimiteExcedido son respuestas esperadas);
//   1: archivo o carpeta ilegible, instancia inválida, fallo al guardar, algún algoritmo con estado
//      Error, algoritmos exactos que no coinciden o, en el modo servidor, una carpeta de la interfaz
//      inexistente o un puerto que no se puede abrir;
//   2: argumentos incorrectos.
constexpr int kSalidaExito = 0;
constexpr int kSalidaError = 1;
constexpr int kSalidaUsoIncorrecto = 2;

// argumentos: lo escrito después del nombre del programa, por ejemplo {"resolver", "a.json"}.
// Nunca lanza excepciones: todo error se informa en `errores` y se refleja en el código devuelto.
int ejecutarLineaDeComandos(const std::vector<std::string>& argumentos, std::ostream& salida,
                            std::ostream& errores);

}  // namespace routeopt
