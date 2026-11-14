#pragma once

// Estructuras compartidas por todo el motor (ver docs/IMPLEMENTACION.md, sección 4).

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace routeopt {

struct Coordenadas {
    double x = 0.0;  // En coordenadas geográficas: longitud.
    double y = 0.0;  // En coordenadas geográficas: latitud.
};

struct Ubicacion {
    std::string id;
    std::string nombre;
    // std::optional: el valor puede faltar (en JSON, null). "if (coordenadas)" pregunta si existe,
    // y "*coordenadas" o "coordenadas->x" lo usan.
    std::optional<Coordenadas> coordenadas;
};

// enum class: cada valor se escribe con su tipo delante (TipoCoordenadas::Ninguna) y no se mezcla
// con números enteros.
enum class TipoCoordenadas { Cartesianas, Geograficas, Ninguna };

// Grafo completo representado por su matriz de distancias V x V.
// El vértice 0 es el almacén; los vértices 1..n son los clientes.
struct Grafo {
    std::vector<std::vector<double>> distancias;

    std::size_t numVertices() const { return distancias.size(); }
    // El caso vacío evita calcular 0 - 1 con size_t (sin signo), que daría un número enorme.
    std::size_t numClientes() const { return distancias.empty() ? 0 : distancias.size() - 1; }
};

struct Instancia {
    std::string id;
    std::string unidadDistancia;
    TipoCoordenadas tipoCoordenadas = TipoCoordenadas::Ninguna;
    std::vector<Ubicacion> ubicaciones;  // Posición 0: almacén.
    Grafo grafo;
    std::optional<std::uint64_t> semilla;  // Solo en instancias generadas.
};

enum class Algoritmo { Backtracking, HeldKarp, PrimDfs, NearestNeighbor };

enum class Estado { Completado, NoAplicable, LimiteExcedido, Error };

struct Metricas {
    double tiempoMs = 0.0;
    std::size_t memoriaBytes = 0;
    std::uint64_t operaciones = 0;                   // Consultas a la matriz de distancias.
    std::optional<std::uint64_t> estadosProcesados;  // Ausente en Prim + DFS y Nearest Neighbor.
};

struct Resultado {
    Algoritmo algoritmo = Algoritmo::Backtracking;
    Estado estado = Estado::Error;
    std::vector<int> ruta;               // Vacía cuando no hay ruta (null en JSON).
    std::optional<double> costoTotal;    // Solo si existe una ruta válida.
    std::optional<Metricas> metricas;    // Ausente si el algoritmo no llegó a ejecutarse.
    std::string mensaje;                 // Vacío cuando no hay nada que explicar (null en JSON).
};

// Textos de los enum, los mismos que aparecen en el JSON y en la consola. Son "inline" porque
// están definidas en esta cabecera. El return final nunca se alcanza (el switch cubre todos los
// valores), pero sin él el compilador avisa que la función podría terminar sin devolver nada.
inline const char* aTexto(Algoritmo algoritmo) {
    switch (algoritmo) {
        case Algoritmo::Backtracking: return "Backtracking";
        case Algoritmo::HeldKarp: return "HeldKarp";
        case Algoritmo::PrimDfs: return "PrimDfs";
        case Algoritmo::NearestNeighbor: return "NearestNeighbor";
    }
    return "Desconocido";
}

inline const char* aTexto(TipoCoordenadas tipo) {
    switch (tipo) {
        case TipoCoordenadas::Cartesianas: return "cartesianas";
        case TipoCoordenadas::Geograficas: return "geograficas";
        case TipoCoordenadas::Ninguna: return "ninguna";
    }
    return "desconocido";
}

inline const char* aTexto(Estado estado) {
    switch (estado) {
        case Estado::Completado: return "Completado";
        case Estado::NoAplicable: return "NoAplicable";
        case Estado::LimiteExcedido: return "LimiteExcedido";
        case Estado::Error: return "Error";
    }
    return "Desconocido";
}

}  // namespace routeopt
