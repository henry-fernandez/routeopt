// Pruebas del formato JSON: carga de instancias, reglas de coherencia, errores, ida y vuelta
// (guardar y volver a cargar) y formato de salida de los resultados.

#include <cmath>
#include <filesystem>
#include <string>
#include <vector>

#include "Comprobar.h"
#include "core/Grafo.h"
#include "core/Modelo.h"
#include "io/JsonInstancia.h"
#include "io/JsonResultado.h"

using namespace routeopt;

namespace {

// ROUTEOPT_DIR_FUENTE la define CMake con la carpeta raíz del proyecto.
const std::string kDirInstancias = std::string(ROUTEOPT_DIR_FUENTE) + "/data/instancias/";
// Los archivos que generan las pruebas quedan dentro de build/, nunca en el código fuente.
const std::string kDirTemporal = std::string(ROUTEOPT_DIR_COMPILACION) + "/salida_test_json/";

// Intenta leer el texto y devuelve los errores (vacío si la instancia es válida).
std::vector<std::string> erroresAlLeer(const std::string& texto) {
    try {
        leerInstanciaDesdeTexto(texto);
    } catch (const ErrorInstancia& error) {
        return error.errores();
    }
    return {};
}

bool hayErrorCon(const std::string& texto, const std::string& fragmento) {
    for (const std::string& error : erroresAlLeer(texto)) {
        if (error.find(fragmento) != std::string::npos) {
            return true;
        }
    }
    return false;
}

// Instancia mínima válida con matriz; los casos de error la modifican.
const char* kBaseMatriz = R"({
  "id": "base", "unidadDistancia": "metros", "tipoCoordenadas": "ninguna",
  "ubicaciones": [ {"id": "ALM", "nombre": "Almacén"}, {"id": "C1", "nombre": "Cliente"} ],
  "matrizDistancias": [[0, 4], [6, 0]]
})";

void probarInstanciasDeReferencia() {
    const Instancia ejemplo = cargarInstancia(kDirInstancias + "ejemplo_n3.json");
    COMPROBAR(ejemplo.id == "ejemplo_n3");
    COMPROBAR(ejemplo.tipoCoordenadas == TipoCoordenadas::Cartesianas);
    COMPROBAR(ejemplo.ubicaciones.size() == 4);
    COMPROBAR(ejemplo.ubicaciones[0].nombre == "Almacén central");  // Tildes en UTF-8.
    COMPROBAR(ejemplo.grafo.numClientes() == 3);
    COMPROBAR_CERCANO(ejemplo.grafo.distancias[0][2], 5.0);  // Euclidiana calculada.
    COMPROBAR(!ejemplo.semilla);

    const Instancia asimetrica = cargarInstancia(kDirInstancias + "asimetrica_n4.json");
    COMPROBAR(asimetrica.tipoCoordenadas == TipoCoordenadas::Ninguna);
    COMPROBAR(asimetrica.unidadDistancia == "kilometros");
    COMPROBAR(asimetrica.grafo.numClientes() == 4);
    COMPROBAR(asimetrica.grafo.distancias[0][1] == 4.0);
    COMPROBAR(asimetrica.grafo.distancias[1][0] == 5.0);
    COMPROBAR(!esSimetrica(asimetrica.grafo));
    COMPROBAR(!asimetrica.ubicaciones[2].coordenadas);

    // Geográfica sin matriz: distancias en línea recta, en metros.
    const Instancia lima = cargarInstancia(kDirInstancias + "reales/ejemplo_lima_n5.json");
    COMPROBAR(lima.tipoCoordenadas == TipoCoordenadas::Geograficas);
    COMPROBAR(lima.unidadDistancia == "metros");
    COMPROBAR(lima.grafo.numClientes() == 5);
    COMPROBAR(lima.grafo.distancias[0][1] > 8400.0 && lima.grafo.distancias[0][1] < 8450.0);
    COMPROBAR(esSimetrica(lima.grafo));
    COMPROBAR(cumpleDesigualdadTriangular(lima.grafo));
}

void probarModalidadesYCoherencia() {
    COMPROBAR(erroresAlLeer(kBaseMatriz).empty());

    // Matriz y coordenadas: prevalece la matriz (aunque las coordenadas den otra distancia).
    const Instancia ambas = leerInstanciaDesdeTexto(R"({
      "id": "ambas", "unidadDistancia": "unidades", "tipoCoordenadas": "cartesianas",
      "ubicaciones": [ {"id": "A", "nombre": "A", "coordenadas": {"x": 0, "y": 0}},
                       {"id": "B", "nombre": "B", "coordenadas": {"x": 3, "y": 4}} ],
      "matrizDistancias": [[0, 9], [9, 0]] })");
    COMPROBAR(ambas.grafo.distancias[0][1] == 9.0);

    // Geográficas con matriz: válido.
    COMPROBAR(erroresAlLeer(R"({
      "id": "geo", "unidadDistancia": "metros", "tipoCoordenadas": "geograficas",
      "ubicaciones": [ {"id": "A", "nombre": "A", "coordenadas": {"x": -77.03, "y": -12.04}},
                       {"id": "B", "nombre": "B", "coordenadas": {"x": -77.01, "y": -12.06}} ],
      "matrizDistancias": [[0, 3200], [3500, 0]] })").empty());

    // Geográficas sin matriz: distancias en línea recta sobre la superficie terrestre, en la unidad
    // de la instancia.
    const char* geoSinMatriz = R"({
      "id": "geo", "unidadDistancia": "UNIDAD", "tipoCoordenadas": "geograficas",
      "ubicaciones": [ {"id": "A", "nombre": "A", "coordenadas": {"x": -77.03, "y": -12.04}},
                       {"id": "B", "nombre": "B", "coordenadas": {"x": -77.01, "y": -12.06}} ] })";
    const auto conUnidad = [geoSinMatriz](const std::string& unidad) {
        std::string texto = geoSinMatriz;
        texto.replace(texto.find("UNIDAD"), 6, unidad);
        return texto;
    };
    const Instancia geoMetros = leerInstanciaDesdeTexto(conUnidad("metros"));
    COMPROBAR(geoMetros.grafo.distancias[0][1] > 3100.0 && geoMetros.grafo.distancias[0][1] < 3150.0);
    COMPROBAR(geoMetros.grafo.distancias[1][0] == geoMetros.grafo.distancias[0][1]);
    const Instancia geoKilometros = leerInstanciaDesdeTexto(conUnidad("kilometros"));
    COMPROBAR_CERCANO(geoKilometros.grafo.distancias[0][1], geoMetros.grafo.distancias[0][1] / 1000.0);
    // En "unidades" no se sabe a qué equivale una distancia geográfica.
    COMPROBAR(hayErrorCon(conUnidad("unidades"), "unidadDistancia debe ser 'metros' o 'kilometros'"));

    // Geográficas sin matriz y con una coordenada faltante o fuera de rango.
    COMPROBAR(hayErrorCon(R"({
      "id": "geo", "unidadDistancia": "metros", "tipoCoordenadas": "geograficas",
      "ubicaciones": [ {"id": "A", "nombre": "A", "coordenadas": {"x": -77.03, "y": -12.04}},
                       {"id": "B", "nombre": "B"} ] })",
                      "posición 1 no tiene coordenadas"));
    COMPROBAR(hayErrorCon(R"({
      "id": "geo", "unidadDistancia": "metros", "tipoCoordenadas": "geograficas",
      "ubicaciones": [ {"id": "A", "nombre": "A", "coordenadas": {"x": -77.03, "y": -12.04}},
                       {"id": "B", "nombre": "B", "coordenadas": {"x": -12.06, "y": -100.2}} ] })",
                      "posición 1 tiene una latitud (y) fuera de [-90, 90]"));

    // Sin coordenadas y sin matriz: no hay de dónde sacar distancias.
    COMPROBAR(hayErrorCon(R"({
      "id": "x", "unidadDistancia": "metros", "tipoCoordenadas": "ninguna",
      "ubicaciones": [ {"id": "A", "nombre": "A"}, {"id": "B", "nombre": "B"} ] })",
                      "'matrizDistancias' es obligatoria"));

    // Cartesianas sin matriz y con una coordenada faltante.
    COMPROBAR(hayErrorCon(R"({
      "id": "x", "unidadDistancia": "unidades", "tipoCoordenadas": "cartesianas",
      "ubicaciones": [ {"id": "A", "nombre": "A", "coordenadas": {"x": 0, "y": 0}},
                       {"id": "B", "nombre": "B"} ] })",
                      "posición 1 no tiene coordenadas"));
}

void probarErroresDeFormato() {
    COMPROBAR(hayErrorCon(R"({ "id": "x", )", "JSON mal formado"));

    // Un número fuera del rango de double también se informa como instancia inválida.
    COMPROBAR(hayErrorCon(R"({
      "id": "x", "unidadDistancia": "metros", "tipoCoordenadas": "ninguna",
      "ubicaciones": [ {"id": "A", "nombre": "A"}, {"id": "B", "nombre": "B"} ],
      "matrizDistancias": [[0, 1e400], [1, 0]] })",
                          "JSON mal formado"));
    COMPROBAR(hayErrorCon("[1, 2, 3]", "debe ser un objeto JSON"));

    COMPROBAR(hayErrorCon(R"({
      "unidadDistancia": "metros", "tipoCoordenadas": "ninguna",
      "ubicaciones": [ {"id": "A", "nombre": "A"}, {"id": "B", "nombre": "B"} ],
      "matrizDistancias": [[0, 1], [1, 0]] })",
                          "campo obligatorio 'id'"));

    COMPROBAR(hayErrorCon(R"({
      "id": 7, "unidadDistancia": "metros", "tipoCoordenadas": "ninguna",
      "ubicaciones": [ {"id": "A", "nombre": "A"}, {"id": "B", "nombre": "B"} ],
      "matrizDistancias": [[0, 1], [1, 0]] })",
                          "'id' que no es texto"));

    // Errata en el nombre de un campo: se rechaza en lugar de ignorarse en silencio.
    COMPROBAR(hayErrorCon(R"({
      "id": "x", "unidadDistancia": "metros", "tipoCoordenadas": "ninguna",
      "ubicaciones": [ {"id": "A", "nombre": "A"}, {"id": "B", "nombre": "B"} ],
      "matrizDistancia": [[0, 1], [1, 0]] })",
                          "campo desconocido: 'matrizDistancia'"));

    COMPROBAR(hayErrorCon(R"({
      "id": "x", "unidadDistancia": "metros", "tipoCoordenadas": "polares",
      "ubicaciones": [ {"id": "A", "nombre": "A"}, {"id": "B", "nombre": "B"} ],
      "matrizDistancias": [[0, 1], [1, 0]] })",
                          "tipoCoordenadas debe ser"));

    COMPROBAR(hayErrorCon(R"({
      "id": "x", "unidadDistancia": "metros", "tipoCoordenadas": "ninguna",
      "ubicaciones": {"id": "A"}, "matrizDistancias": [[0]] })",
                          "'ubicaciones' debe ser una lista"));

    COMPROBAR(hayErrorCon(R"({
      "id": "x", "unidadDistancia": "metros", "tipoCoordenadas": "ninguna",
      "ubicaciones": [ {"id": "A", "nombre": "A"}, {"id": "B"} ],
      "matrizDistancias": [[0, 1], [1, 0]] })",
                          "posición 1 no tiene el campo obligatorio 'nombre'"));

    COMPROBAR(hayErrorCon(R"({
      "id": "x", "unidadDistancia": "unidades", "tipoCoordenadas": "cartesianas",
      "ubicaciones": [ {"id": "A", "nombre": "A", "coordenadas": {"x": 0}},
                       {"id": "B", "nombre": "B", "coordenadas": {"x": 1, "y": 1}} ] })",
                          "sin el número 'y'"));

    COMPROBAR(hayErrorCon(R"({
      "id": "x", "unidadDistancia": "unidades", "tipoCoordenadas": "cartesianas",
      "ubicaciones": [ {"id": "A", "nombre": "A", "coordenadas": {"x": "0", "y": 0}},
                       {"id": "B", "nombre": "B", "coordenadas": {"x": 1, "y": 1}} ] })",
                          "sin el número 'x'"));

    COMPROBAR(hayErrorCon(R"({
      "id": "x", "unidadDistancia": "unidades", "tipoCoordenadas": "cartesianas",
      "ubicaciones": [ {"id": "A", "nombre": "A", "coordenadas": [0, 0]},
                       {"id": "B", "nombre": "B", "coordenadas": {"x": 1, "y": 1}} ] })",
                          "no es un objeto {x, y}"));

    // Una arista faltante (null) o un texto en la matriz no son números.
    COMPROBAR(hayErrorCon(R"({
      "id": "x", "unidadDistancia": "metros", "tipoCoordenadas": "ninguna",
      "ubicaciones": [ {"id": "A", "nombre": "A"}, {"id": "B", "nombre": "B"} ],
      "matrizDistancias": [[0, null], [1, 0]] })",
                          "matrizDistancias[0][1] no es un número"));

    COMPROBAR(hayErrorCon(R"({
      "id": "x", "unidadDistancia": "metros", "tipoCoordenadas": "ninguna",
      "ubicaciones": [ {"id": "A", "nombre": "A"}, {"id": "B", "nombre": "B"} ],
      "matrizDistancias": [[0, 1], [1, 0]], "semilla": -3 })",
                          "'semilla' debe ser un entero no negativo"));

    // Se informan varios errores a la vez.
    COMPROBAR(erroresAlLeer(R"({
      "id": 1, "unidadDistancia": 2, "tipoCoordenadas": "ninguna",
      "ubicaciones": [ {"id": "A", "nombre": "A"}, {"id": "B", "nombre": "B"} ],
      "matrizDistancias": [[0, 1], [1, 0]] })").size() == 2);
}

void probarErroresDeValidacion() {
    // Errores detectados por validarInstancia() después de leer el JSON.
    COMPROBAR(hayErrorCon(R"({
      "id": "x", "unidadDistancia": "metros", "tipoCoordenadas": "ninguna",
      "ubicaciones": [ {"id": "A", "nombre": "A"}, {"id": "B", "nombre": "B"} ],
      "matrizDistancias": [[0, -1], [1, 0]] })",
                          "[0][1] es negativa"));

    COMPROBAR(hayErrorCon(R"({
      "id": "x", "unidadDistancia": "metros", "tipoCoordenadas": "ninguna",
      "ubicaciones": [ {"id": "A", "nombre": "A"}, {"id": "A", "nombre": "B"} ],
      "matrizDistancias": [[0, 1], [1, 0]] })",
                          "repite el identificador 'A'"));

    COMPROBAR(hayErrorCon(R"({
      "id": "x", "unidadDistancia": "metros", "tipoCoordenadas": "ninguna",
      "ubicaciones": [ {"id": "A", "nombre": "A"}, {"id": "B", "nombre": "B"} ],
      "matrizDistancias": [[0, 1, 2], [1, 0, 2], [2, 2, 0]] })",
                          "3 filas pero hay 2 ubicaciones"));

    COMPROBAR(hayErrorCon(R"({
      "id": "x", "unidadDistancia": "millas", "tipoCoordenadas": "ninguna",
      "ubicaciones": [ {"id": "A", "nombre": "A"}, {"id": "B", "nombre": "B"} ],
      "matrizDistancias": [[0, 1], [1, 0]] })",
                          "unidadDistancia"));

    COMPROBAR(hayErrorCon(R"({
      "id": "x", "unidadDistancia": "metros", "tipoCoordenadas": "ninguna",
      "ubicaciones": [ {"id": "A", "nombre": "A"} ], "matrizDistancias": [[0]] })",
                          "al menos un cliente"));

    // Archivo inexistente.
    bool lanzo = false;
    try {
        cargarInstancia(kDirInstancias + "no_existe.json");
    } catch (const std::runtime_error& error) {
        lanzo = prueba::contiene(error.what(), "No se pudo abrir");
    }
    COMPROBAR(lanzo);
}

void probarIdaYVuelta() {
    const std::filesystem::path carpeta = kDirTemporal;
    std::filesystem::remove_all(carpeta);

    // Cartesiana generada, sin matriz: al recargar se recalcula la misma matriz y se conserva la semilla.
    Instancia original = cargarInstancia(kDirInstancias + "ejemplo_n3.json");
    original.semilla = 42;
    const std::string rutaCartesiana = (carpeta / "sub" / "cartesiana.json").string();  // Crea carpetas.
    guardarInstancia(original, rutaCartesiana, false);
    const Instancia recargada = cargarInstancia(rutaCartesiana);
    COMPROBAR(recargada.id == original.id);
    COMPROBAR(recargada.semilla && *recargada.semilla == 42);
    COMPROBAR(recargada.ubicaciones.size() == original.ubicaciones.size());
    COMPROBAR(recargada.ubicaciones[1].nombre == "Bodega Norte");
    COMPROBAR(recargada.ubicaciones[1].coordenadas->y == 7.5);
    COMPROBAR(recargada.grafo.distancias == original.grafo.distancias);
    COMPROBAR(!instanciaAJson(original, false).contains("matrizDistancias"));

    // Con matriz: los double se recuperan exactamente.
    Instancia conMatriz = cargarInstancia(kDirInstancias + "asimetrica_n4.json");
    conMatriz.grafo.distancias[1][2] = 2.0 / 3.0;
    const std::string rutaMatriz = (carpeta / "matriz.json").string();
    guardarInstancia(conMatriz, rutaMatriz, true);
    const Instancia matrizRecargada = cargarInstancia(rutaMatriz);
    COMPROBAR(matrizRecargada.grafo.distancias == conMatriz.grafo.distancias);
    COMPROBAR(!matrizRecargada.ubicaciones[0].coordenadas);

    // Geográfica, sin matriz: al recargar se recalcula la misma matriz a partir de las coordenadas.
    const Instancia geografica = cargarInstancia(kDirInstancias + "reales/ejemplo_lima_n5.json");
    const std::string rutaGeografica = (carpeta / "geografica.json").string();
    guardarInstancia(geografica, rutaGeografica, false);
    const Instancia geograficaRecargada = cargarInstancia(rutaGeografica);
    COMPROBAR(geograficaRecargada.tipoCoordenadas == TipoCoordenadas::Geograficas);
    COMPROBAR(geograficaRecargada.ubicaciones[1].coordenadas->x == -77.0297);
    COMPROBAR(geograficaRecargada.grafo.distancias == geografica.grafo.distancias);
    COMPROBAR(!instanciaAJson(geografica, false).contains("matrizDistancias"));

    // No se permite guardar sin matriz cuando no se podría recalcular al recargar: sin coordenadas,
    // o geográficas en una unidad que no sea metros ni kilómetros.
    Instancia sinCoordenadas = conMatriz;  // tipoCoordenadas = ninguna.
    Instancia geograficaEnUnidades = geografica;
    geograficaEnUnidades.unidadDistancia = "unidades";
    for (const Instancia& noRecalculable : {sinCoordenadas, geograficaEnUnidades}) {
        bool lanzo = false;
        try {
            instanciaAJson(noRecalculable, false);
        } catch (const std::invalid_argument&) {
            lanzo = true;
        }
        COMPROBAR(lanzo);
        COMPROBAR(instanciaAJson(noRecalculable, true).contains("matrizDistancias"));
    }

    std::filesystem::remove_all(carpeta);
}

void probarSalidaDeResultados() {
    Resultado completado;
    completado.algoritmo = Algoritmo::HeldKarp;
    completado.estado = Estado::Completado;
    completado.ruta = {0, 1, 3, 2, 0};
    completado.costoTotal = 30.6899;
    completado.metricas = Metricas{0.012, 512, 48, 12};

    // Mismo formato y orden de campos que el ejemplo de docs/IMPLEMENTACION.md (sección 9); los
    // valores de esta prueba son ilustrativos.
    COMPROBAR(resultadoAJson(completado, "piloto_n3_s42").dump() ==
              R"({"instancia":"piloto_n3_s42","algoritmo":"HeldKarp","estado":"Completado",)"
              R"("ruta":[0,1,3,2,0],"costoTotal":30.6899,)"
              R"("metricas":{"tiempoMs":0.012,"memoriaBytes":512,"operaciones":48,"estadosProcesados":12},)"
              R"("mensaje":null})");

    // Algoritmo no ejecutado: ruta, costo y métricas en null; mensaje con el motivo.
    Resultado noAplicable;
    noAplicable.algoritmo = Algoritmo::PrimDfs;
    noAplicable.estado = Estado::NoAplicable;
    noAplicable.mensaje = "La matriz es asimétrica";
    const auto json = resultadoAJson(noAplicable, "asimetrica_n4");
    COMPROBAR(json["estado"] == "NoAplicable");
    COMPROBAR(json["ruta"].is_null());
    COMPROBAR(json["costoTotal"].is_null());
    COMPROBAR(json["metricas"].is_null());
    COMPROBAR(json["mensaje"] == "La matriz es asimétrica");

    // Sin estados procesados (Prim + DFS, Nearest Neighbor): null dentro de metricas.
    Resultado heuristico = completado;
    heuristico.algoritmo = Algoritmo::NearestNeighbor;
    heuristico.metricas->estadosProcesados.reset();
    COMPROBAR(resultadoAJson(heuristico, "x")["metricas"]["estadosProcesados"].is_null());

    const auto lista = resultadosAJson({completado, noAplicable}, "x");
    COMPROBAR(lista.is_array() && lista.size() == 2);
    COMPROBAR(lista[1]["algoritmo"] == "PrimDfs");
}

}  // namespace

int main() {
    probarInstanciasDeReferencia();
    probarModalidadesYCoherencia();
    probarErroresDeFormato();
    probarErroresDeValidacion();
    probarIdaYVuelta();
    probarSalidaDeResultados();
    return prueba::terminarPruebas();
}
