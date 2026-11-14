// Punto de entrada de routeopt. Toda la lógica está en cli/LineaDeComandos.

#include <iostream>
#include <string>
#include <vector>

#ifdef _WIN32  // Solo se compila en Windows: el compilador define _WIN32.
// Versión reducida de windows.h y sin las macros min/max (libstdc++ de MinGW ya define NOMINMAX).
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include "cli/LineaDeComandos.h"

int main(int argc, char* argv[]) {
#ifdef _WIN32
    // La consola de Windows no usa UTF-8 por defecto; sin esto las tildes se verían mal.
    // Se restaura al terminar para no alterar la consola del usuario.
    const unsigned int paginaAnterior = GetConsoleOutputCP();
    SetConsoleOutputCP(CP_UTF8);
#endif

    std::vector<std::string> argumentos;
    for (int i = 1; i < argc; ++i) {
        argumentos.emplace_back(argv[i]);
    }
    const int codigo = routeopt::ejecutarLineaDeComandos(argumentos, std::cout, std::cerr);

#ifdef _WIN32
    // Lo que quede pendiente se imprime antes de devolver la consola a su configuración original.
    std::cout.flush();
    SetConsoleOutputCP(paginaAnterior);
#endif
    return codigo;
}
