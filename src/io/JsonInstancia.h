#pragma once

// Formato de entrada JSON de instancias (ver docs/IMPLEMENTACION.md, sección 5).

#include <stdexcept>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "core/Modelo.h"

namespace routeopt {

// Instancia que no se pudo cargar. Contiene todos los errores encontrados, no solo el primero.
class ErrorInstancia : public std::runtime_error {
public:
    explicit ErrorInstancia(std::vector<std::string> errores);
    const std::vector<std::string>& errores() const { return errores_; }

private:
    std::vector<std::string> errores_;
};

// Convierte el JSON en una instancia lista para los algoritmos:
//   1. comprueba los campos y sus tipos (los campos desconocidos se rechazan para detectar erratas);
//   2. aplica las reglas de coherencia: la matriz, si existe, prevalece; sin matriz, las distancias
//      se calculan con las coordenadas (euclidianas si son cartesianas; en línea recta sobre la
//      superficie terrestre si son geográficas, en metros o kilómetros);
//   3. valida la instancia completa con validarInstancia().
// Lanza ErrorInstancia si algo falla.
Instancia instanciaDesdeJson(const nlohmann::json& json);
Instancia leerInstanciaDesdeTexto(const std::string& texto);
Instancia cargarInstancia(const std::string& rutaArchivo);

// Carga todos los archivos .json de la carpeta (sin entrar en subcarpetas), ordenados por nombre de
// archivo. Lanza std::runtime_error si la carpeta no existe, si no tiene archivos .json, si alguno
// no se puede cargar o si dos archivos tienen el mismo id; el mensaje indica los archivos con problemas.
std::vector<Instancia> cargarInstanciasDeCarpeta(const std::string& carpeta);

// incluirMatriz = false omite matrizDistancias; solo se permite con coordenadas cartesianas, o
// geográficas en metros o kilómetros, porque al volver a cargar la matriz se recalcula a partir
// de ellas. En otro caso lanza std::invalid_argument.
nlohmann::ordered_json instanciaAJson(const Instancia& instancia, bool incluirMatriz);
void guardarInstancia(const Instancia& instancia, const std::string& rutaArchivo, bool incluirMatriz);

}  // namespace routeopt
