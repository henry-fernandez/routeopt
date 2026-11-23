// Pruebas de la lógica de la API (POST /api/ejecuciones y GET /api/health): se llama directamente
// a procesarEjecucion() con el cuerpo de la solicitud, sin abrir un puerto. La capa HTTP se prueba
// en test_servidor.

#include <cmath>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "Comprobar.h"
#include "api/Api.h"
#include "io/Archivos.h"

using namespace routeopt;
using nlohmann::json;
using prueba::contiene;

namespace {

const std::string kDirInstancias = std::string(ROUTEOPT_DIR_FUENTE) + "/data/instancias/";

// Cuerpo de una solicitud con la instancia de un archivo y, si se indican, los algoritmos.
std::string solicitudCon(const std::string& archivo, const std::vector<std::string>& algoritmos = {}) {
    json solicitud;
    solicitud["instancia"] = json::parse(leerArchivoTexto(kDirInstancias + archivo));
    if (!algoritmos.empty()) {
        solicitud["algoritmos"] = algoritmos;
    }
    return solicitud.dump();
}

// true si la respuesta es un error con ese código y alguno de sus mensajes contiene el fragmento.
bool esErrorCon(const RespuestaApi& respuesta, int codigoHttp, const std::string& fragmento) {
    if (respuesta.codigoHttp != codigoHttp) {
        return false;
    }
    const json cuerpo = json::parse(respuesta.cuerpo);
    if (!cuerpo.is_object() || cuerpo.size() != 1 || !cuerpo["errores"].is_array()) {
        return false;
    }
    for (const json& error : cuerpo["errores"]) {
        if (contiene(error.get<std::string>(), fragmento)) {
            return true;
        }
    }
    return false;
}

void probarEjecucionCompleta() {
    const RespuestaApi respuesta = procesarEjecucion(solicitudCon("ejemplo_n3.json"));
    COMPROBAR(respuesta.codigoHttp == 200);
    const json cuerpo = json::parse(respuesta.cuerpo);

    COMPROBAR(cuerpo["instancia"] == "ejemplo_n3");
    COMPROBAR(cuerpo["clientes"] == 3);
    COMPROBAR(cuerpo["recomendacion"]["algoritmo"] == "Backtracking");
    COMPROBAR(cuerpo["recomendacion"]["categoria"] == "pequena");
    COMPROBAR(contiene(cuerpo["recomendacion"]["motivo"].get<std::string>(), "Instancia pequeña"));

    // Sin "algoritmos" se ejecutan los cuatro, en el orden habitual, y cada resultado es un registro
    // de experimento con su referencia y su desviación.
    const json& resultados = cuerpo["resultados"];
    COMPROBAR(resultados.is_array() && resultados.size() == 4);
    const std::vector<std::string> nombres{"Backtracking", "HeldKarp", "PrimDfs", "NearestNeighbor"};
    for (std::size_t i = 0; i < nombres.size(); ++i) {
        const json& r = resultados[i];
        COMPROBAR(r["instancia"] == "ejemplo_n3");
        COMPROBAR(r["algoritmo"] == nombres[i]);
        COMPROBAR(r["estado"] == "Completado");
        COMPROBAR(std::fabs(r["costoTotal"].get<double>() - 30.6899) < 1e-4);
        COMPROBAR(r["ruta"].size() == 5);
        COMPROBAR(r["metricas"]["tiempoMs"].is_number());
        COMPROBAR(r["clientes"] == 3);
        COMPROBAR(r["repeticiones"] == 1);
        COMPROBAR(r["tipoReferencia"] == "optimo");
        COMPROBAR(r["desviacionPct"] == 0.0);
    }

    // Los campos de la respuesta aparecen en el orden del contrato.
    COMPROBAR(respuesta.cuerpo.find("\"instancia\"") < respuesta.cuerpo.find("\"recomendacion\""));
    COMPROBAR(respuesta.cuerpo.find("\"recomendacion\"") < respuesta.cuerpo.find("\"resultados\""));
}

void probarSeleccionDeAlgoritmos() {
    // Se ejecutan solo los pedidos, sin repetir y en el orden habitual aunque se pidan en otro.
    const RespuestaApi respuesta =
        procesarEjecucion(solicitudCon("ejemplo_n3.json", {"nearest", "heldkarp", "nearest"}));
    COMPROBAR(respuesta.codigoHttp == 200);
    const json resultados = json::parse(respuesta.cuerpo)["resultados"];
    COMPROBAR(resultados.size() == 2);
    COMPROBAR(resultados[0]["algoritmo"] == "HeldKarp");
    COMPROBAR(resultados[1]["algoritmo"] == "NearestNeighbor");

    // Sin un algoritmo exacto la referencia es la mejor ruta encontrada.
    const json aproximados =
        json::parse(procesarEjecucion(solicitudCon("ejemplo_n3.json", {"primdfs", "nearest"})).cuerpo)["resultados"];
    COMPROBAR(aproximados.size() == 2);
    COMPROBAR(aproximados[0]["tipoReferencia"] == "mejorConocida");
}

void probarEstadosEsperados() {
    // Matriz asimétrica: Prim + DFS no aplica, y eso no es un error de la solicitud.
    const RespuestaApi asimetrica = procesarEjecucion(solicitudCon("asimetrica_n4.json"));
    COMPROBAR(asimetrica.codigoHttp == 200);
    const json resultados = json::parse(asimetrica.cuerpo)["resultados"];
    COMPROBAR(resultados[2]["algoritmo"] == "PrimDfs");
    COMPROBAR(resultados[2]["estado"] == "NoAplicable");
    COMPROBAR(resultados[2]["ruta"].is_null());
    COMPROBAR(resultados[2]["metricas"].is_null());
    COMPROBAR(resultados[2]["repeticiones"] == 0);
    COMPROBAR(contiene(resultados[2]["mensaje"].get<std::string>(), "asimétrica"));
    COMPROBAR(resultados[3]["estado"] == "Completado");

    // Instancia geográfica sin matriz, como las que envía la interfaz del mapa: distancias en línea recta.
    const RespuestaApi lima = procesarEjecucion(solicitudCon("reales/ejemplo_lima_n5.json"));
    COMPROBAR(lima.codigoHttp == 200);
    const json cuerpoLima = json::parse(lima.cuerpo);
    COMPROBAR(cuerpoLima["clientes"] == 5);
    for (const json& r : cuerpoLima["resultados"]) {
        COMPROBAR(r["estado"] == "Completado");
    }
    COMPROBAR(std::fabs(cuerpoLima["resultados"][1]["costoTotal"].get<double>() - 27363.04) < 0.01);

    // Instancia grande: los exactos superan su límite y la recomendación es Nearest Neighbor.
    json grande;
    grande["id"] = "grande_n25";
    grande["unidadDistancia"] = "unidades";
    grande["tipoCoordenadas"] = "cartesianas";
    for (int i = 0; i <= 25; ++i) {
        grande["ubicaciones"].push_back({{"id", i == 0 ? "ALM" : "C" + std::to_string(i)},
                                         {"nombre", "Lugar " + std::to_string(i)},
                                         {"coordenadas", {{"x", (i * 37) % 101}, {"y", (i * 53) % 97}}}});
    }
    json solicitud;
    solicitud["instancia"] = grande;
    const RespuestaApi respuestaGrande = procesarEjecucion(solicitud.dump());
    COMPROBAR(respuestaGrande.codigoHttp == 200);
    const json cuerpoGrande = json::parse(respuestaGrande.cuerpo);
    COMPROBAR(cuerpoGrande["recomendacion"]["algoritmo"] == "NearestNeighbor");
    COMPROBAR(cuerpoGrande["recomendacion"]["categoria"] == "grande");
    COMPROBAR(cuerpoGrande["resultados"][0]["estado"] == "LimiteExcedido");
    COMPROBAR(cuerpoGrande["resultados"][1]["estado"] == "LimiteExcedido");
    COMPROBAR(cuerpoGrande["resultados"][3]["tipoReferencia"] == "mejorConocida");
}

void probarErroresDeSolicitud() {
    COMPROBAR(esErrorCon(procesarEjecucion(""), 400, "JSON mal formado"));
    COMPROBAR(esErrorCon(procesarEjecucion("{ \"instancia\": "), 400, "JSON mal formado"));
    COMPROBAR(esErrorCon(procesarEjecucion("[1, 2]"), 400, "debe ser un objeto JSON"));
    COMPROBAR(esErrorCon(procesarEjecucion("{}"), 400, "campo obligatorio 'instancia'"));
    COMPROBAR(esErrorCon(procesarEjecucion(R"({"instancia": 7})"), 400, "debe ser un objeto JSON"));

    // Errata en un campo de la solicitud.
    json conErrata = json::parse(solicitudCon("ejemplo_n3.json"));
    conErrata["algoritmo"] = "heldkarp";
    COMPROBAR(esErrorCon(procesarEjecucion(conErrata.dump()), 400, "campo desconocido: 'algoritmo'"));

    // Algoritmos: nombre desconocido (distingue mayúsculas), lista vacía y tipos incorrectos.
    COMPROBAR(esErrorCon(procesarEjecucion(solicitudCon("ejemplo_n3.json", {"heldkarp", "dijkstra"})), 400,
                         "Algoritmo desconocido 'dijkstra'"));
    COMPROBAR(esErrorCon(procesarEjecucion(solicitudCon("ejemplo_n3.json", {"HeldKarp"})), 400,
                         "Algoritmo desconocido 'HeldKarp'"));
    json algoritmosInvalidos = json::parse(solicitudCon("ejemplo_n3.json"));
    algoritmosInvalidos["algoritmos"] = json::array();
    COMPROBAR(esErrorCon(procesarEjecucion(algoritmosInvalidos.dump()), 400, "al menos un nombre"));
    algoritmosInvalidos["algoritmos"] = "heldkarp";
    COMPROBAR(esErrorCon(procesarEjecucion(algoritmosInvalidos.dump()), 400, "debe ser una lista"));
    algoritmosInvalidos["algoritmos"] = {1, 2};
    COMPROBAR(esErrorCon(procesarEjecucion(algoritmosInvalidos.dump()), 400, "solo textos"));

    // Instancia inválida: se informan todos sus errores, junto con los de la lista de algoritmos.
    const RespuestaApi invalida = procesarEjecucion(R"({
      "instancia": {"id": "", "unidadDistancia": "millas", "tipoCoordenadas": "ninguna",
                    "ubicaciones": [{"id": "ALM", "nombre": "A"}, {"id": "C1", "nombre": "B"}],
                    "matrizDistancias": [[0, 1], [1, 0]]},
      "algoritmos": ["voraz"] })");
    COMPROBAR(esErrorCon(invalida, 400, "La instancia no tiene identificador"));
    COMPROBAR(esErrorCon(invalida, 400, "unidadDistancia debe ser"));
    COMPROBAR(esErrorCon(invalida, 400, "Algoritmo desconocido 'voraz'"));
    COMPROBAR(json::parse(invalida.cuerpo)["errores"].size() == 3);
}

void probarSaludYErrores() {
    const RespuestaApi salud = procesarSalud();
    COMPROBAR(salud.codigoHttp == 200);
    COMPROBAR(json::parse(salud.cuerpo) == json({{"estado", "ok"}}));

    COMPROBAR(json::parse(cuerpoDeError("No existe GET /api/x")) == json({{"errores", {"No existe GET /api/x"}}}));
}

}  // namespace

int main() {
    probarEjecucionCompleta();
    probarSeleccionDeAlgoritmos();
    probarEstadosEsperados();
    probarErroresDeSolicitud();
    probarSaludYErrores();
    return prueba::terminarPruebas();
}
