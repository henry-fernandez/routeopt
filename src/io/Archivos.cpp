#include "io/Archivos.h"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace routeopt {

// Modo binario (al leer y al escribir): los bytes pasan tal cual, sin que Windows convierta los
// saltos de línea. Así un archivo generado es idéntico en cualquier sistema.
std::string leerArchivoTexto(const std::string& rutaArchivo) {
    std::ifstream archivo(rutaArchivo, std::ios::binary);
    if (!archivo) {
        throw std::runtime_error("No se pudo abrir el archivo '" + rutaArchivo + "'");
    }
    std::ostringstream contenido;
    contenido << archivo.rdbuf();  // Vuelca el archivo completo de una sola vez.
    return contenido.str();
}

void escribirArchivoTexto(const std::string& rutaArchivo, const std::string& contenido) {
    const std::filesystem::path ruta(rutaArchivo);
    if (ruta.has_parent_path()) {
        std::filesystem::create_directories(ruta.parent_path());
    }
    std::ofstream archivo(ruta, std::ios::binary);
    if (!archivo) {
        throw std::runtime_error("No se pudo escribir el archivo '" + rutaArchivo + "'");
    }
    archivo << contenido;
    if (!archivo) {
        throw std::runtime_error("Error al escribir el archivo '" + rutaArchivo + "'");
    }
}

}  // namespace routeopt
