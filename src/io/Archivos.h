#pragma once

// Lectura y escritura de archivos de texto. Los errores se informan con std::runtime_error.

#include <string>

namespace routeopt {

std::string leerArchivoTexto(const std::string& rutaArchivo);

// Crea las carpetas intermedias si no existen y reemplaza el archivo si ya existía.
void escribirArchivoTexto(const std::string& rutaArchivo, const std::string& contenido);

}  // namespace routeopt
