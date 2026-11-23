#include "api/Api.h"

#include <exception>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "algorithms/Algoritmos.h"
#include "algorithms/Recomendacion.h"
#include "core/Modelo.h"
#include "experiments/Experimento.h"
#include "io/JsonInstancia.h"
#include "io/JsonResultado.h"

namespace routeopt {

using nlohmann::json;
using nlohmann::ordered_json;

namespace {

constexpr int kHttpCorrecto = 200;
constexpr int kHttpSolicitudIncorrecta = 400;
constexpr int kHttpErrorInterno = 500;

RespuestaApi respuestaDeError(int codigoHttp, const std::vector<std::string>& errores) {
    ordered_json cuerpo;
    cuerpo["errores"] = errores;
    return {codigoHttp, cuerpo.dump(2)};
}

// Lee la lista "algoritmos". Los devuelve sin repetir y en el orden habitual (el de
// kTodosLosAlgoritmos), sin importar el orden de la solicitud. Los problemas se agregan a `errores`.
std::vector<Algoritmo> leerAlgoritmos(const json& valor, std::vector<std::string>& errores) {
    if (!valor.is_array() || valor.empty()) {
        errores.push_back("'algoritmos' debe ser una lista con al menos un nombre de algoritmo");
        return {};
    }
    std::set<Algoritmo> pedidos;
    for (const json& elemento : valor) {
        if (!elemento.is_string()) {
            errores.push_back("'algoritmos' debe contener solo textos");
            continue;
        }
        const std::string nombre = elemento.get<std::string>();
        const std::optional<Algoritmo> algoritmo = algoritmoDesdeNombre(nombre);
        if (algoritmo) {
            pedidos.insert(*algoritmo);
        } else {
            errores.push_back("Algoritmo desconocido '" + nombre +
                              "'. Valores válidos: backtracking, heldkarp, primdfs, nearest");
        }
    }

    std::vector<Algoritmo> algoritmos;
    for (const Algoritmo algoritmo : kTodosLosAlgoritmos) {
        if (pedidos.count(algoritmo) > 0) {
            algoritmos.push_back(algoritmo);
        }
    }
    return algoritmos;
}

ordered_json recomendacionAJson(const Recomendacion& recomendacion) {
    ordered_json salida;
    salida["algoritmo"] = aTexto(recomendacion.algoritmo);
    salida["categoria"] = recomendacion.categoria;
    salida["motivo"] = recomendacion.motivo;
    return salida;
}

}  // namespace

std::string cuerpoDeError(const std::string& mensaje) {
    return respuestaDeError(kHttpErrorInterno, {mensaje}).cuerpo;
}

RespuestaApi procesarSalud() {
    ordered_json cuerpo;
    cuerpo["estado"] = "ok";
    return {kHttpCorrecto, cuerpo.dump(2)};
}

RespuestaApi procesarEjecucion(const std::string& cuerpoSolicitud) {
    try {
        json raiz;
        try {
            raiz = json::parse(cuerpoSolicitud);
        } catch (const json::exception& error) {
            return respuestaDeError(kHttpSolicitudIncorrecta, {std::string("JSON mal formado: ") + error.what()});
        }
        if (!raiz.is_object()) {
            return respuestaDeError(kHttpSolicitudIncorrecta, {"La solicitud debe ser un objeto JSON"});
        }

        // Como al cargar una instancia, se reúnen todos los errores antes de responder.
        std::vector<std::string> errores;
        for (auto it = raiz.begin(); it != raiz.end(); ++it) {
            if (it.key() != "instancia" && it.key() != "algoritmos") {
                errores.push_back("La solicitud tiene un campo desconocido: '" + it.key() + "'");
            }
        }

        Instancia instancia;
        if (!raiz.contains("instancia")) {
            errores.push_back("La solicitud no tiene el campo obligatorio 'instancia'");
        } else {
            try {
                instancia = instanciaDesdeJson(raiz["instancia"]);
            } catch (const ErrorInstancia& error) {
                errores.insert(errores.end(), error.errores().begin(), error.errores().end());
            }
        }

        std::vector<Algoritmo> algoritmos = kTodosLosAlgoritmos;
        if (raiz.contains("algoritmos")) {
            algoritmos = leerAlgoritmos(raiz["algoritmos"], errores);
        }
        if (!errores.empty()) {
            return respuestaDeError(kHttpSolicitudIncorrecta, errores);
        }

        // El experimento de una sola instancia y una sola medición aporta la referencia y la
        // desviación de cada algoritmo, igual que en el modo experimento.
        const std::vector<RegistroExperimento> registros = ejecutarExperimento({instancia}, 1, algoritmos);

        ordered_json cuerpo;
        cuerpo["instancia"] = instancia.id;
        cuerpo["clientes"] = instancia.grafo.numClientes();
        cuerpo["recomendacion"] = recomendacionAJson(recomendarAlgoritmo(instancia.grafo.numClientes()));
        cuerpo["resultados"] = ordered_json::array();
        for (const RegistroExperimento& registro : registros) {
            cuerpo["resultados"].push_back(registroAJson(registro));
        }
        return {kHttpCorrecto, cuerpo.dump(2)};
    } catch (const std::exception& error) {
        // Por ejemplo, algoritmos exactos que no coinciden o falta de memoria.
        return respuestaDeError(kHttpErrorInterno, {std::string("Fallo inesperado: ") + error.what()});
    }
}

}  // namespace routeopt
