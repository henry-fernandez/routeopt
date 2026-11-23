#include "io/JsonInstancia.h"

#include <algorithm>
#include <filesystem>
#include <map>
#include <set>

#include "core/Grafo.h"
#include "core/Validacion.h"
#include "io/Archivos.h"

namespace routeopt {

// json para leer (el orden de los campos no importa) y ordered_json para escribir (los campos
// quedan en el orden del formato).
using nlohmann::json;
using nlohmann::ordered_json;

namespace {

// Las funciones de lectura no se detienen en el primer error: lo agregan a `errores` y siguen,
// para informar todos los problemas de la instancia a la vez.

std::string unirErrores(const std::vector<std::string>& errores) {
    std::string texto = "Instancia inválida:";
    for (const std::string& error : errores) {
        texto += "\n  - " + error;
    }
    return texto;
}

// Registra cada campo del objeto que no esté en `permitidos` (it.key() es el nombre del campo).
void rechazarCamposDesconocidos(const json& objeto, const std::set<std::string>& permitidos,
                                const std::string& contexto, std::vector<std::string>& errores) {
    for (auto it = objeto.begin(); it != objeto.end(); ++it) {
        if (permitidos.count(it.key()) == 0) {
            errores.push_back(contexto + "tiene un campo desconocido: '" + it.key() + "'");
        }
    }
}

// Lee un campo de texto obligatorio. Devuelve false (y registra el error) si falta o no es texto.
bool leerTextoObligatorio(const json& objeto, const std::string& campo, const std::string& contexto,
                          std::string& destino, std::vector<std::string>& errores) {
    if (!objeto.contains(campo)) {
        errores.push_back(contexto + "no tiene el campo obligatorio '" + campo + "'");
        return false;
    }
    if (!objeto[campo].is_string()) {
        errores.push_back(contexto + "tiene '" + campo + "' que no es texto");
        return false;
    }
    destino = objeto[campo].get<std::string>();
    return true;
}

// Devuelve las coordenadas, o nullopt si tienen errores.
std::optional<Coordenadas> leerCoordenadas(const json& valor, const std::string& contexto,
                                           std::vector<std::string>& errores) {
    if (!valor.is_object()) {
        errores.push_back(contexto + "tiene 'coordenadas' que no es un objeto {x, y}");
        return std::nullopt;
    }
    rechazarCamposDesconocidos(valor, {"x", "y"}, contexto + "en 'coordenadas' ", errores);
    bool correcto = true;
    for (const char* eje : {"x", "y"}) {
        if (!valor.contains(eje) || !valor[eje].is_number()) {
            errores.push_back(contexto + "tiene 'coordenadas' sin el número '" + eje + "'");
            correcto = false;
        }
    }
    if (!correcto) {
        return std::nullopt;
    }
    return Coordenadas{valor["x"].get<double>(), valor["y"].get<double>()};
}

std::vector<Ubicacion> leerUbicaciones(const json& valor, std::vector<std::string>& errores) {
    std::vector<Ubicacion> ubicaciones;
    if (!valor.is_array()) {
        errores.push_back("'ubicaciones' debe ser una lista");
        return ubicaciones;
    }
    for (std::size_t i = 0; i < valor.size(); ++i) {
        const json& elemento = valor[i];
        const std::string contexto = "La ubicación en la posición " + std::to_string(i) + " ";
        if (!elemento.is_object()) {
            errores.push_back(contexto + "no es un objeto");
            continue;
        }
        rechazarCamposDesconocidos(elemento, {"id", "nombre", "coordenadas"}, contexto, errores);
        Ubicacion ubicacion;
        leerTextoObligatorio(elemento, "id", contexto, ubicacion.id, errores);
        leerTextoObligatorio(elemento, "nombre", contexto, ubicacion.nombre, errores);
        if (elemento.contains("coordenadas")) {
            ubicacion.coordenadas = leerCoordenadas(elemento["coordenadas"], contexto, errores);
        }
        ubicaciones.push_back(ubicacion);
    }
    return ubicaciones;
}

// Las distancias entre coordenadas geográficas solo se calculan en estas dos unidades.
bool unidadPermiteDistanciasGeograficas(const std::string& unidad) {
    return unidad == "metros" || unidad == "kilometros";
}

std::vector<std::vector<double>> leerMatriz(const json& valor, std::vector<std::string>& errores) {
    std::vector<std::vector<double>> matriz;
    if (!valor.is_array()) {
        errores.push_back("'matrizDistancias' debe ser una lista de filas");
        return matriz;
    }
    for (std::size_t i = 0; i < valor.size(); ++i) {
        if (!valor[i].is_array()) {
            errores.push_back("La fila " + std::to_string(i) + " de 'matrizDistancias' no es una lista");
            continue;
        }
        std::vector<double> fila;
        for (std::size_t j = 0; j < valor[i].size(); ++j) {
            if (!valor[i][j].is_number()) {
                errores.push_back("matrizDistancias[" + std::to_string(i) + "][" + std::to_string(j) +
                                  "] no es un número");
                continue;
            }
            fila.push_back(valor[i][j].get<double>());
        }
        matriz.push_back(fila);
    }
    return matriz;
}

}  // namespace

// what() devuelve todos los errores juntos; move evita copiar la lista.
ErrorInstancia::ErrorInstancia(std::vector<std::string> errores)
    : std::runtime_error(unirErrores(errores)), errores_(std::move(errores)) {}

Instancia instanciaDesdeJson(const json& raiz) {
    if (!raiz.is_object()) {
        throw ErrorInstancia({"El contenido debe ser un objeto JSON"});
    }

    // Primero se revisan los campos y sus tipos; los errores se acumulan y se informan juntos.
    std::vector<std::string> errores;
    const std::string contexto = "La instancia ";
    rechazarCamposDesconocidos(
        raiz, {"id", "unidadDistancia", "tipoCoordenadas", "ubicaciones", "matrizDistancias", "semilla"},
        contexto, errores);

    Instancia instancia;
    leerTextoObligatorio(raiz, "id", contexto, instancia.id, errores);
    leerTextoObligatorio(raiz, "unidadDistancia", contexto, instancia.unidadDistancia, errores);

    std::string tipo;
    if (leerTextoObligatorio(raiz, "tipoCoordenadas", contexto, tipo, errores)) {
        if (tipo == "cartesianas") {
            instancia.tipoCoordenadas = TipoCoordenadas::Cartesianas;
        } else if (tipo == "geograficas") {
            instancia.tipoCoordenadas = TipoCoordenadas::Geograficas;
        } else if (tipo == "ninguna") {
            instancia.tipoCoordenadas = TipoCoordenadas::Ninguna;
        } else {
            errores.push_back("tipoCoordenadas debe ser 'cartesianas', 'geograficas' o 'ninguna'");
        }
    }

    if (raiz.contains("semilla")) {
        if (raiz["semilla"].is_number_unsigned()) {
            instancia.semilla = raiz["semilla"].get<std::uint64_t>();
        } else {
            errores.push_back("'semilla' debe ser un entero no negativo");
        }
    }

    if (raiz.contains("ubicaciones")) {
        instancia.ubicaciones = leerUbicaciones(raiz["ubicaciones"], errores);
    } else {
        errores.push_back(contexto + "no tiene el campo obligatorio 'ubicaciones'");
    }

    const bool hayMatriz = raiz.contains("matrizDistancias");
    std::vector<std::vector<double>> matriz;
    if (hayMatriz) {
        matriz = leerMatriz(raiz["matrizDistancias"], errores);
    }

    if (!errores.empty()) {
        throw ErrorInstancia(errores);
    }

    // Con los campos correctos, se decide de dónde salen las distancias.
    if (hayMatriz) {
        instancia.grafo.distancias = matriz;  // La matriz prevalece sobre las coordenadas.
    } else if (instancia.tipoCoordenadas == TipoCoordenadas::Ninguna) {
        throw ErrorInstancia({"Sin coordenadas (tipoCoordenadas = 'ninguna') la 'matrizDistancias' es obligatoria"});
    } else {
        // Sin matriz, las distancias se calculan a partir de las coordenadas.
        for (std::size_t i = 0; i < instancia.ubicaciones.size(); ++i) {
            if (!instancia.ubicaciones[i].coordenadas) {
                errores.push_back("La ubicación en la posición " + std::to_string(i) + " no tiene coordenadas");
            }
        }
        if (!errores.empty()) {
            throw ErrorInstancia(errores);
        }
        if (instancia.tipoCoordenadas == TipoCoordenadas::Cartesianas) {
            instancia.grafo.distancias = construirMatrizEuclidiana(instancia.ubicaciones);
        } else if (unidadPermiteDistanciasGeograficas(instancia.unidadDistancia)) {
            // Geográficas: línea recta sobre la superficie terrestre, en la unidad de la instancia.
            instancia.grafo.distancias = construirMatrizGeografica(instancia.ubicaciones, instancia.unidadDistancia);
        } else {
            throw ErrorInstancia({"Con coordenadas geográficas y sin 'matrizDistancias', unidadDistancia debe ser "
                                  "'metros' o 'kilometros'"});
        }
    }

    // Por último, la validación completa: identificadores, matriz, coordenadas y unidad.
    errores = validarInstancia(instancia);
    if (!errores.empty()) {
        throw ErrorInstancia(errores);
    }
    return instancia;
}

Instancia leerInstanciaDesdeTexto(const std::string& texto) {
    json raiz;
    try {
        raiz = json::parse(texto);
    } catch (const json::exception& error) {
        // json::exception es la clase base de todos los errores de la librería: sintaxis (parse_error),
        // números fuera del rango de double como 1e400 (out_of_range), etc.
        throw ErrorInstancia({std::string("JSON mal formado: ") + error.what()});
    }
    return instanciaDesdeJson(raiz);
}

Instancia cargarInstancia(const std::string& rutaArchivo) {
    return leerInstanciaDesdeTexto(leerArchivoTexto(rutaArchivo));
}

std::vector<Instancia> cargarInstanciasDeCarpeta(const std::string& carpeta) {
    namespace fs = std::filesystem;  // Alias: fs:: en lugar de std::filesystem::.
    if (!fs::is_directory(carpeta)) {
        throw std::runtime_error("La carpeta '" + carpeta + "' no existe");
    }

    std::vector<fs::path> archivos;
    for (const fs::directory_entry& entrada : fs::directory_iterator(carpeta)) {
        if (entrada.is_regular_file() && entrada.path().extension() == ".json") {
            archivos.push_back(entrada.path());
        }
    }
    if (archivos.empty()) {
        throw std::runtime_error("La carpeta '" + carpeta + "' no contiene archivos .json");
    }
    std::sort(archivos.begin(), archivos.end());  // El sistema de archivos no garantiza un orden.

    std::vector<Instancia> instancias;
    std::map<std::string, std::string> archivoDeId;  // id de la instancia -> archivo que lo usa.
    for (const fs::path& archivo : archivos) {
        const std::string nombre = archivo.filename().string();
        Instancia instancia;
        try {
            instancia = cargarInstancia(archivo.string());
        } catch (const std::exception& error) {
            throw std::runtime_error("No se pudo cargar '" + nombre + "': " + error.what());
        }
        // Dos instancias con el mismo id no se podrían distinguir en los resultados.
        if (archivoDeId.count(instancia.id) > 0) {
            throw std::runtime_error("Los archivos '" + archivoDeId[instancia.id] + "' y '" + nombre +
                                     "' tienen el mismo id '" + instancia.id + "'");
        }
        archivoDeId[instancia.id] = nombre;
        instancias.push_back(instancia);
    }
    return instancias;
}

ordered_json instanciaAJson(const Instancia& instancia, bool incluirMatriz) {
    // Sin matriz, el archivo solo se puede volver a cargar si las distancias se recalculan a partir
    // de las coordenadas: cartesianas, o geográficas en metros o kilómetros.
    const bool recalculable =
        instancia.tipoCoordenadas == TipoCoordenadas::Cartesianas ||
        (instancia.tipoCoordenadas == TipoCoordenadas::Geograficas &&
         unidadPermiteDistanciasGeograficas(instancia.unidadDistancia));
    if (!incluirMatriz && !recalculable) {
        throw std::invalid_argument("Solo las instancias con coordenadas cartesianas, o geográficas en metros o "
                                    "kilómetros, pueden guardarse sin matriz");
    }
    ordered_json salida;
    salida["id"] = instancia.id;
    salida["unidadDistancia"] = instancia.unidadDistancia;
    salida["tipoCoordenadas"] = aTexto(instancia.tipoCoordenadas);
    if (instancia.semilla) {
        salida["semilla"] = *instancia.semilla;
    }
    salida["ubicaciones"] = ordered_json::array();
    for (const Ubicacion& ubicacion : instancia.ubicaciones) {
        ordered_json elemento;
        elemento["id"] = ubicacion.id;
        elemento["nombre"] = ubicacion.nombre;
        if (ubicacion.coordenadas) {
            // Las llaves anidadas forman el objeto {"x": ..., "y": ...}.
            elemento["coordenadas"] = {{"x", ubicacion.coordenadas->x}, {"y", ubicacion.coordenadas->y}};
        }
        salida["ubicaciones"].push_back(elemento);
    }
    if (incluirMatriz) {
        salida["matrizDistancias"] = instancia.grafo.distancias;
    }
    return salida;
}

void guardarInstancia(const Instancia& instancia, const std::string& rutaArchivo, bool incluirMatriz) {
    // dump(2): texto con sangría de 2 espacios. El "\n" final deja el archivo terminado en un salto
    // de línea.
    escribirArchivoTexto(rutaArchivo, instanciaAJson(instancia, incluirMatriz).dump(2) + "\n");
}

}  // namespace routeopt
