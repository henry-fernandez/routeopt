// Pruebas del núcleo: matriz euclidiana, propiedades del grafo, validaciones y costo de rutas.

#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

#include "Comprobar.h"
#include "core/Grafo.h"
#include "core/Modelo.h"
#include "core/Numerico.h"
#include "core/Validacion.h"

using namespace routeopt;
using prueba::contiene;

namespace {

// Instancia de ejemplo de docs/IMPLEMENTACION.md (sección 5): almacén y 3 clientes.
Instancia instanciaEjemploN3() {
    Instancia instancia;
    instancia.id = "ejemplo_n3";
    instancia.unidadDistancia = "unidades";
    instancia.tipoCoordenadas = TipoCoordenadas::Cartesianas;
    instancia.ubicaciones = {
        {"ALM", "Almacén central", Coordenadas{0.0, 0.0}},
        {"C1", "Bodega Norte", Coordenadas{2.0, 7.5}},
        {"C2", "Tienda Sur", Coordenadas{-3.0, -4.0}},
        {"C3", "Mercado Este", Coordenadas{6.0, 1.0}},
    };
    instancia.grafo.distancias = construirMatrizEuclidiana(instancia.ubicaciones);
    return instancia;
}

// Matriz asimétrica válida de 3 vértices (ida y vuelta con costos distintos).
Grafo grafoAsimetrico() {
    Grafo grafo;
    grafo.distancias = {
        {0.0, 2.0, 9.0},
        {1.0, 0.0, 6.0},
        {7.0, 3.0, 0.0},
    };
    return grafo;
}

bool contieneTexto(const std::vector<std::string>& errores, const std::string& texto) {
    for (const std::string& error : errores) {
        if (error.find(texto) != std::string::npos) {
            return true;
        }
    }
    return false;
}

// true si calcularCostoRuta() rechaza la ruta con std::out_of_range.
bool costoRechazado(const Grafo& grafo, const std::vector<int>& ruta) {
    try {
        calcularCostoRuta(grafo, ruta);
    } catch (const std::out_of_range&) {
        return true;
    }
    return false;
}

void probarTolerancia() {
    COMPROBAR(menorOIgual(1.0, 2.0));
    COMPROBAR(menorOIgual(2.0, 2.0));
    COMPROBAR(menorOIgual(0.1 + 0.2, 0.3));  // Mayor por redondeo, pero se acepta como igual.
    COMPROBAR(!menorOIgual(2.1, 2.0));
}

void probarMatrizEuclidiana() {
    const Instancia instancia = instanciaEjemploN3();
    const auto& d = instancia.grafo.distancias;

    COMPROBAR(d.size() == 4);
    COMPROBAR_CERCANO(d[0][2], 5.0);  // (0,0) -> (-3,-4): triángulo 3-4-5.
    COMPROBAR_CERCANO(d[0][1], std::sqrt(60.25));
    COMPROBAR_CERCANO(d[3][2], std::sqrt(106.0));
    for (std::size_t i = 0; i < d.size(); ++i) {
        COMPROBAR(d[i][i] == 0.0);
        for (std::size_t j = 0; j < d.size(); ++j) {
            COMPROBAR(d[i][j] == d[j][i]);
        }
    }

    // Sin coordenadas no se puede calcular la matriz.
    std::vector<Ubicacion> sinCoordenadas = instancia.ubicaciones;
    sinCoordenadas[2].coordenadas.reset();
    bool lanzo = false;
    try {
        construirMatrizEuclidiana(sinCoordenadas);
    } catch (const std::invalid_argument&) {
        lanzo = true;
    }
    COMPROBAR(lanzo);
}

void probarPropiedadesDelGrafo() {
    const Instancia instancia = instanciaEjemploN3();
    COMPROBAR(esSimetrica(instancia.grafo));
    COMPROBAR(cumpleDesigualdadTriangular(instancia.grafo));  // Toda matriz euclidiana la cumple.

    COMPROBAR(!esSimetrica(grafoAsimetrico()));

    // Diferencias solo por redondeo se consideran simétricas.
    Grafo casiSimetrico;
    casiSimetrico.distancias = {{0.0, 0.1 + 0.2}, {0.3, 0.0}};
    COMPROBAR(esSimetrica(casiSimetrico));

    // Ir de 0 a 2 directo (10) cuesta más que pasar por 1 (1 + 1): no es métrica.
    Grafo noMetrico;
    noMetrico.distancias = {
        {0.0, 1.0, 10.0},
        {1.0, 0.0, 1.0},
        {10.0, 1.0, 0.0},
    };
    COMPROBAR(esSimetrica(noMetrico));
    COMPROBAR(!cumpleDesigualdadTriangular(noMetrico));
}

void probarValidarGrafo() {
    COMPROBAR(validarGrafo(instanciaEjemploN3().grafo).empty());
    COMPROBAR(validarGrafo(grafoAsimetrico()).empty());  // La asimetría está permitida.

    Grafo vacio;
    COMPROBAR(contieneTexto(validarGrafo(vacio), "al menos un cliente"));

    Grafo soloAlmacen;
    soloAlmacen.distancias = {{0.0}};
    COMPROBAR(contieneTexto(validarGrafo(soloAlmacen), "al menos un cliente"));

    Grafo noCuadrado;
    noCuadrado.distancias = {{0.0, 1.0}, {1.0}};
    COMPROBAR(contieneTexto(validarGrafo(noCuadrado), "no es cuadrada"));

    Grafo negativo = grafoAsimetrico();
    negativo.distancias[1][2] = -4.0;
    COMPROBAR(contieneTexto(validarGrafo(negativo), "[1][2] es negativa"));

    Grafo infinito = grafoAsimetrico();
    infinito.distancias[0][1] = std::numeric_limits<double>::infinity();
    COMPROBAR(contieneTexto(validarGrafo(infinito), "[0][1] no es un número finito"));

    Grafo noNumero = grafoAsimetrico();
    noNumero.distancias[2][0] = std::numeric_limits<double>::quiet_NaN();
    COMPROBAR(contieneTexto(validarGrafo(noNumero), "[2][0] no es un número finito"));

    Grafo diagonal = grafoAsimetrico();
    diagonal.distancias[1][1] = 0.5;
    COMPROBAR(contieneTexto(validarGrafo(diagonal), "diagonal [1][1]"));

    // Se informan todos los errores, no solo el primero.
    Grafo variosErrores = grafoAsimetrico();
    variosErrores.distancias[0][1] = -1.0;
    variosErrores.distancias[2][2] = 3.0;
    COMPROBAR(validarGrafo(variosErrores).size() == 2);
}

void probarValidarInstancia() {
    COMPROBAR(validarInstancia(instanciaEjemploN3()).empty());

    Instancia sinId = instanciaEjemploN3();
    sinId.id = "";
    COMPROBAR(contieneTexto(validarInstancia(sinId), "no tiene identificador"));

    Instancia unidadInvalida = instanciaEjemploN3();
    unidadInvalida.unidadDistancia = "millas";
    COMPROBAR(contieneTexto(validarInstancia(unidadInvalida), "unidadDistancia"));

    Instancia idRepetido = instanciaEjemploN3();
    idRepetido.ubicaciones[3].id = "C1";
    COMPROBAR(contieneTexto(validarInstancia(idRepetido), "repite el identificador 'C1'"));

    Instancia idVacio = instanciaEjemploN3();
    idVacio.ubicaciones[1].id = "";
    COMPROBAR(contieneTexto(validarInstancia(idVacio), "posición 1 no tiene identificador"));

    Instancia sinNombre = instanciaEjemploN3();
    sinNombre.ubicaciones[2].nombre = "";
    COMPROBAR(contieneTexto(validarInstancia(sinNombre), "posición 2 no tiene nombre"));

    // Un texto formado solo por espacios cuenta como vacío.
    Instancia enBlanco = instanciaEjemploN3();
    enBlanco.id = "   ";
    enBlanco.ubicaciones[1].id = " \t";
    enBlanco.ubicaciones[3].nombre = "  ";
    const auto erroresEnBlanco = validarInstancia(enBlanco);
    COMPROBAR(contieneTexto(erroresEnBlanco, "La instancia no tiene identificador"));
    COMPROBAR(contieneTexto(erroresEnBlanco, "posición 1 no tiene identificador"));
    COMPROBAR(contieneTexto(erroresEnBlanco, "posición 3 no tiene nombre"));
    COMPROBAR(erroresEnBlanco.size() == 3);

    // Espacios dentro de un texto con contenido sí están permitidos.
    Instancia conEspacios = instanciaEjemploN3();
    conEspacios.ubicaciones[1].id = "C 1";
    COMPROBAR(validarInstancia(conEspacios).empty());

    Instancia faltanCoordenadas = instanciaEjemploN3();
    faltanCoordenadas.ubicaciones[3].coordenadas.reset();
    COMPROBAR(contieneTexto(validarInstancia(faltanCoordenadas), "posición 3 no tiene coordenadas"));

    // Con tipoCoordenadas = ninguna, las coordenadas no son obligatorias.
    Instancia soloMatriz = instanciaEjemploN3();
    soloMatriz.tipoCoordenadas = TipoCoordenadas::Ninguna;
    for (Ubicacion& u : soloMatriz.ubicaciones) {
        u.coordenadas.reset();
    }
    COMPROBAR(validarInstancia(soloMatriz).empty());

    Instancia tamanoDistinto = instanciaEjemploN3();
    tamanoDistinto.ubicaciones.pop_back();
    COMPROBAR(contieneTexto(validarInstancia(tamanoDistinto), "4 filas pero hay 3 ubicaciones"));

    Instancia soloAlmacen = instanciaEjemploN3();
    soloAlmacen.ubicaciones.resize(1);
    soloAlmacen.grafo.distancias = {{0.0}};
    COMPROBAR(contieneTexto(validarInstancia(soloAlmacen), "al menos un cliente"));

    // Los errores de la matriz también se informan al validar la instancia.
    Instancia matrizInvalida = instanciaEjemploN3();
    matrizInvalida.grafo.distancias[2][1] = -1.0;
    COMPROBAR(contieneTexto(validarInstancia(matrizInvalida), "[2][1] es negativa"));
}

void probarValidarRuta() {
    const Grafo grafo = instanciaEjemploN3().grafo;  // n = 3 clientes.

    COMPROBAR(validarRuta(grafo, {0, 1, 3, 2, 0}).empty());
    COMPROBAR(validarRuta(grafo, {0, 3, 2, 1, 0}).empty());

    COMPROBAR(contiene(validarRuta(grafo, {0, 1, 2, 0}), "se esperaban 5"));
    COMPROBAR(contiene(validarRuta(grafo, {0, 1, 2, 3, 0, 0}), "se esperaban 5"));
    COMPROBAR(contiene(validarRuta(grafo, {}), "se esperaban 5"));
    COMPROBAR(contiene(validarRuta(grafo, {1, 0, 2, 3, 0}), "comenzar y terminar"));
    COMPROBAR(contiene(validarRuta(grafo, {0, 1, 2, 3, 1}), "comenzar y terminar"));
    COMPROBAR(contiene(validarRuta(grafo, {0, 1, 1, 3, 0}), "más de una vez"));
    COMPROBAR(contiene(validarRuta(grafo, {0, 1, 4, 3, 0}), "índice 4"));
    COMPROBAR(contiene(validarRuta(grafo, {0, 1, -2, 3, 0}), "índice -2"));
    COMPROBAR(contiene(validarRuta(grafo, {0, 1, 0, 3, 0}), "índice 0"));  // Almacén en medio.

    // Caso mínimo: un solo cliente.
    Grafo unCliente;
    unCliente.distancias = {{0.0, 4.0}, {6.0, 0.0}};
    COMPROBAR(validarRuta(unCliente, {0, 1, 0}).empty());
}

void probarCostoRuta() {
    const Grafo grafo = instanciaEjemploN3().grafo;

    // Ruta óptima del ejemplo: 0 -> 1 -> 3 -> 2 -> 0.
    const double esperado = std::sqrt(60.25) + std::sqrt(58.25) + std::sqrt(106.0) + 5.0;
    COMPROBAR_CERCANO(calcularCostoRuta(grafo, {0, 1, 3, 2, 0}), esperado);
    COMPROBAR(std::fabs(esperado - 30.6899) < 1e-4);

    // En una matriz simétrica recorrer la ruta al revés cuesta lo mismo.
    COMPROBAR_CERCANO(calcularCostoRuta(grafo, {0, 2, 3, 1, 0}), esperado);

    // En una matriz asimétrica el sentido importa: incluye el regreso al almacén.
    const Grafo asimetrico = grafoAsimetrico();
    COMPROBAR_CERCANO(calcularCostoRuta(asimetrico, {0, 1, 2, 0}), 2.0 + 6.0 + 7.0);
    COMPROBAR_CERCANO(calcularCostoRuta(asimetrico, {0, 2, 1, 0}), 9.0 + 3.0 + 1.0);

    // Un índice inexistente no produce un costo inventado.
    COMPROBAR(costoRechazado(asimetrico, {0, 5, 0}));   // Índice demasiado grande.
    COMPROBAR(costoRechazado(asimetrico, {0, -1, 0}));  // Índice negativo.
}

}  // namespace

int main() {
    probarTolerancia();
    probarMatrizEuclidiana();
    probarPropiedadesDelGrafo();
    probarValidarGrafo();
    probarValidarInstancia();
    probarValidarRuta();
    probarCostoRuta();
    return prueba::terminarPruebas();
}
