// Pruebas básicas: la tolerancia numérica con que se comparan los costos, los textos del modelo y la
// copia de nlohmann/json.

#include "Comprobar.h"
#include "core/Modelo.h"
#include "core/Numerico.h"

#include <nlohmann/json.hpp>
#include <string>

using routeopt::casiIguales;

int main() {
    // El caso clásico: 0.1 + 0.2 no es exactamente 0.3 en double.
    COMPROBAR(0.1 + 0.2 != 0.3);
    COMPROBAR(casiIguales(0.1 + 0.2, 0.3));

    // Valores iguales y diferencias claramente mayores a la tolerancia.
    COMPROBAR(casiIguales(27.41, 27.41));
    COMPROBAR(!casiIguales(27.41, 27.42));
    COMPROBAR(!casiIguales(0.0, 1e-6));

    // Cerca de cero el margen mínimo es 1e-9 (por el max(1, ...)).
    COMPROBAR(casiIguales(0.0, 5e-10));
    COMPROBAR(!casiIguales(0.0, 2e-9));

    // Con valores grandes el margen crece en proporción: 1e-9 * 45832.7 ≈ 4.6e-5.
    COMPROBAR(casiIguales(45832.7, 45832.7 + 4e-5));
    COMPROBAR(!casiIguales(45832.7, 45832.7 + 1e-4));

    // Simetría de la comparación.
    COMPROBAR(casiIguales(1.0 + 1e-10, 1.0) == casiIguales(1.0, 1.0 + 1e-10));

    // Un grafo vacío no tiene vértices, y los textos del modelo coinciden con los del contrato JSON.
    routeopt::Grafo grafo;
    COMPROBAR(grafo.numVertices() == 0);
    COMPROBAR(grafo.numClientes() == 0);
    COMPROBAR(std::string(routeopt::aTexto(routeopt::Algoritmo::HeldKarp)) == "HeldKarp");
    COMPROBAR(std::string(routeopt::aTexto(routeopt::Estado::LimiteExcedido)) == "LimiteExcedido");

    // La copia de nlohmann/json en external/ lee un JSON correctamente.
    const auto json = nlohmann::json::parse(R"({"coordenadas": {"x": 2.0, "y": 7.5}})");
    COMPROBAR(json["coordenadas"]["y"].get<double>() == 7.5);

    return prueba::terminarPruebas();
}
