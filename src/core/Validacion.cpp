#include "core/Validacion.h"

#include <cctype>
#include <cmath>
#include <set>
#include <stdexcept>

namespace routeopt {

namespace {

std::string posicion(std::size_t i, std::size_t j) {
    return "[" + std::to_string(i) + "][" + std::to_string(j) + "]";
}

// Un texto formado solo por espacios cuenta como vacío. isspace() necesita un unsigned char: en un
// char, los bytes de las letras con tilde son negativos, y pasarlos sin convertir es comportamiento
// indefinido.
bool estaEnBlanco(const std::string& texto) {
    for (const char c : texto) {
        if (!std::isspace(static_cast<unsigned char>(c))) {
            return false;
        }
    }
    return true;
}

}  // namespace

std::vector<std::string> validarGrafo(const Grafo& grafo) {
    std::vector<std::string> errores;
    const auto& d = grafo.distancias;
    const std::size_t V = grafo.numVertices();

    if (V < 2) {
        errores.push_back("La matriz debe incluir el almacén y al menos un cliente (mínimo 2 x 2)");
        return errores;
    }

    for (std::size_t i = 0; i < V; ++i) {
        if (d[i].size() != V) {
            errores.push_back("La matriz no es cuadrada: la fila " + std::to_string(i) + " tiene " +
                              std::to_string(d[i].size()) + " valores y se esperaban " + std::to_string(V));
        }
    }
    if (!errores.empty()) {
        return errores;  // Sin matriz cuadrada no tiene sentido revisar los valores.
    }

    for (std::size_t i = 0; i < V; ++i) {
        for (std::size_t j = 0; j < V; ++j) {
            const double valor = d[i][j];
            if (!std::isfinite(valor)) {
                errores.push_back("La distancia " + posicion(i, j) + " no es un número finito");
            } else if (valor < 0.0) {
                errores.push_back("La distancia " + posicion(i, j) + " es negativa");
            } else if (i == j && valor != 0.0) {
                errores.push_back("La diagonal " + posicion(i, j) + " debe ser 0");
            }
        }
    }
    return errores;
}

std::vector<std::string> validarInstancia(const Instancia& instancia) {
    std::vector<std::string> errores;

    if (estaEnBlanco(instancia.id)) {
        errores.push_back("La instancia no tiene identificador");
    }
    if (instancia.unidadDistancia != "unidades" && instancia.unidadDistancia != "metros" &&
        instancia.unidadDistancia != "kilometros") {
        errores.push_back("unidadDistancia debe ser 'unidades', 'metros' o 'kilometros'");
    }

    const auto& ubicaciones = instancia.ubicaciones;
    if (ubicaciones.size() < 2) {
        errores.push_back("Debe existir un almacén y al menos un cliente");
    }

    std::set<std::string> idsVistos;
    for (std::size_t i = 0; i < ubicaciones.size(); ++i) {
        const Ubicacion& u = ubicaciones[i];
        const std::string referencia = "La ubicación en la posición " + std::to_string(i);
        if (estaEnBlanco(u.id)) {
            errores.push_back(referencia + " no tiene identificador");
        } else if (idsVistos.count(u.id) > 0) {
            errores.push_back(referencia + " repite el identificador '" + u.id + "'");
        } else {
            idsVistos.insert(u.id);
        }
        if (estaEnBlanco(u.nombre)) {
            errores.push_back(referencia + " no tiene nombre");
        }
        if (instancia.tipoCoordenadas != TipoCoordenadas::Ninguna && !u.coordenadas) {
            errores.push_back(referencia + " no tiene coordenadas");
        }
        if (u.coordenadas && (!std::isfinite(u.coordenadas->x) || !std::isfinite(u.coordenadas->y))) {
            errores.push_back(referencia + " tiene coordenadas no finitas");
        } else if (u.coordenadas && instancia.tipoCoordenadas == TipoCoordenadas::Geograficas) {
            // En coordenadas geográficas, x es la longitud e y la latitud, en grados.
            if (u.coordenadas->y < -90.0 || u.coordenadas->y > 90.0) {
                errores.push_back(referencia + " tiene una latitud (y) fuera de [-90, 90]");
            }
            if (u.coordenadas->x < -180.0 || u.coordenadas->x > 180.0) {
                errores.push_back(referencia + " tiene una longitud (x) fuera de [-180, 180]");
            }
        }
    }

    if (instancia.grafo.numVertices() != ubicaciones.size()) {
        errores.push_back("La matriz tiene " + std::to_string(instancia.grafo.numVertices()) +
                          " filas pero hay " + std::to_string(ubicaciones.size()) + " ubicaciones");
    }

    for (const std::string& error : validarGrafo(instancia.grafo)) {
        errores.push_back(error);
    }
    return errores;
}

std::string validarRuta(const Grafo& grafo, const std::vector<int>& ruta) {
    const std::size_t n = grafo.numClientes();

    if (ruta.size() != n + 2) {
        return "La ruta tiene " + std::to_string(ruta.size()) + " elementos y se esperaban " +
               std::to_string(n + 2);
    }
    if (ruta.front() != 0 || ruta.back() != 0) {
        return "La ruta debe comenzar y terminar en el almacén (0)";
    }

    std::vector<bool> visitado(n + 1, false);
    for (std::size_t k = 1; k + 1 < ruta.size(); ++k) {
        const int v = ruta[k];
        if (v < 1 || static_cast<std::size_t>(v) > n) {
            return "La posición " + std::to_string(k) + " de la ruta tiene el índice " + std::to_string(v) +
                   ", que no es un cliente";
        }
        const std::size_t cliente = static_cast<std::size_t>(v);  // Seguro: v ya está en 1..n.
        if (visitado[cliente]) {
            return "El cliente " + std::to_string(v) + " se visita más de una vez";
        }
        visitado[cliente] = true;
    }
    // Con n + 2 elementos, sin repetidos y todos en 1..n, cada cliente aparece exactamente una vez.
    return "";
}

double calcularCostoRuta(const Grafo& grafo, const std::vector<int>& ruta) {
    double costo = 0.0;
    for (std::size_t k = 0; k + 1 < ruta.size(); ++k) {
        if (ruta[k] < 0 || ruta[k + 1] < 0) {
            throw std::out_of_range("La ruta contiene un índice negativo");
        }
        const auto desde = static_cast<std::size_t>(ruta[k]);
        const auto hasta = static_cast<std::size_t>(ruta[k + 1]);
        costo += grafo.distancias.at(desde).at(hasta);  // at() rechaza los índices demasiado grandes.
    }
    return costo;
}

}  // namespace routeopt
