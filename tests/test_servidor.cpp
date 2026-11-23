// Pruebas del servidor HTTP: se levanta el servidor real en un puerto libre de 127.0.0.1 y se
// consulta con el cliente de cpp-httplib. Comprueban la capa HTTP (rutas, códigos, tipos de
// contenido y archivos de la interfaz); la lógica de la API se prueba en test_api.

#include <filesystem>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>

#include <httplib/httplib.h>
#include <nlohmann/json.hpp>

#include "Comprobar.h"
#include "api/Servidor.h"
#include "io/Archivos.h"

using namespace routeopt;
using nlohmann::json;
using prueba::contiene;

namespace {

const std::string kEjemplo = std::string(ROUTEOPT_DIR_FUENTE) + "/data/instancias/ejemplo_n3.json";
// Carpeta de interfaz de prueba, dentro de build/.
const std::string kCarpetaWeb = std::string(ROUTEOPT_DIR_COMPILACION) + "/salida_test_servidor/web";

void crearInterfazDePrueba() {
    std::filesystem::remove_all(kCarpetaWeb);
    escribirArchivoTexto(kCarpetaWeb + "/index.html", "<!doctype html><title>Prueba</title><h1>RouteOpt</h1>");
    escribirArchivoTexto(kCarpetaWeb + "/js/app.js", "console.log('RouteOpt');");
}

// Tipo de contenido de la respuesta, sin parámetros como el charset.
std::string tipoDeContenido(const httplib::Result& respuesta) {
    const std::string valor = respuesta->get_header_value("Content-Type");
    return valor.substr(0, valor.find(';'));
}

void probarApi(httplib::Client& cliente) {
    const auto salud = cliente.Get("/api/health");
    COMPROBAR(salud && salud->status == 200);
    COMPROBAR(salud && tipoDeContenido(salud) == "application/json");
    COMPROBAR(salud && json::parse(salud->body)["estado"] == "ok");

    json solicitud;
    solicitud["instancia"] = json::parse(leerArchivoTexto(kEjemplo));
    const auto ejecucion = cliente.Post("/api/ejecuciones", solicitud.dump(), "application/json");
    COMPROBAR(ejecucion && ejecucion->status == 200);
    COMPROBAR(ejecucion && tipoDeContenido(ejecucion) == "application/json");
    if (ejecucion && ejecucion->status == 200) {
        const json cuerpo = json::parse(ejecucion->body);
        COMPROBAR(cuerpo["instancia"] == "ejemplo_n3");
        COMPROBAR(cuerpo["resultados"].size() == 4);
        COMPROBAR(cuerpo["recomendacion"]["algoritmo"] == "Backtracking");
        // Las tildes llegan en UTF-8.
        COMPROBAR(contiene(cuerpo["recomendacion"]["motivo"].get<std::string>(), "Instancia pequeña"));
    }

    // Una solicitud inválida responde 400 con la lista de errores en JSON.
    const auto invalida = cliente.Post("/api/ejecuciones", "{ \"instancia\": ", "application/json");
    COMPROBAR(invalida && invalida->status == 400);
    COMPROBAR(invalida && tipoDeContenido(invalida) == "application/json");
    COMPROBAR(invalida && contiene(json::parse(invalida->body)["errores"][0].get<std::string>(), "JSON mal formado"));

    // Ruta o método inexistente dentro de la API: 404 también en JSON.
    const auto sinRuta = cliente.Get("/api/no_existe");
    COMPROBAR(sinRuta && sinRuta->status == 404);
    COMPROBAR(sinRuta && json::parse(sinRuta->body)["errores"][0] == "No existe GET /api/no_existe");
    const auto metodoIncorrecto = cliente.Get("/api/ejecuciones");
    COMPROBAR(metodoIncorrecto && metodoIncorrecto->status == 404);
    COMPROBAR(metodoIncorrecto && tipoDeContenido(metodoIncorrecto) == "application/json");
}

void probarArchivosDeLaInterfaz(httplib::Client& cliente) {
    const auto inicio = cliente.Get("/");
    COMPROBAR(inicio && inicio->status == 200);
    COMPROBAR(inicio && tipoDeContenido(inicio) == "text/html");
    COMPROBAR(inicio && contiene(inicio->body, "<h1>RouteOpt</h1>"));
    COMPROBAR(inicio && inicio->get_header_value("Cache-Control") == "no-cache");

    const auto script = cliente.Get("/js/app.js");
    COMPROBAR(script && script->status == 200);
    COMPROBAR(script && tipoDeContenido(script) == "text/javascript");  // Necesario para los módulos.
    COMPROBAR(script && script->body == "console.log('RouteOpt');");

    const auto inexistente = cliente.Get("/no_existe.html");
    COMPROBAR(inexistente && inexistente->status == 404);
    COMPROBAR(inexistente && tipoDeContenido(inexistente) == "text/plain");

    // No se puede salir de la carpeta de la interfaz.
    const auto fuera = cliente.Get("/../CMakeCache.txt");
    COMPROBAR(fuera && fuera->status != 200);
}

// true si la llamada lanza std::runtime_error con un mensaje que contiene el fragmento.
template <typename Llamada>
bool fallaCon(Llamada llamada, const std::string& fragmento) {
    try {
        llamada();
    } catch (const std::runtime_error& error) {
        return contiene(error.what(), fragmento);
    }
    return false;
}

void probarErroresDeInicio(int puertoOcupado) {
    // Carpeta de interfaz inexistente.
    httplib::Server otro;
    COMPROBAR(fallaCon([&otro] { configurarServidor(otro, kCarpetaWeb + "/no_existe"); }, "no existe"));

    // Puerto ya usado por el servidor de esta prueba: iniciarServidor() no llega a quedarse escuchando.
    std::ostringstream salida;
    COMPROBAR(fallaCon([&salida, puertoOcupado] { iniciarServidor(kCarpetaWeb, puertoOcupado, salida); },
                       "No se pudo abrir el puerto " + std::to_string(puertoOcupado)));
    COMPROBAR(salida.str().empty());
}

}  // namespace

int main() {
    crearInterfazDePrueba();

    httplib::Server servidor;
    configurarServidor(servidor, kCarpetaWeb);
    const int puerto = servidor.bind_to_any_port(kDireccionLocal);
    COMPROBAR(puerto > 0);
    if (puerto <= 0) {
        return prueba::terminarPruebas();
    }
    // El servidor atiende en otro hilo mientras esta prueba hace de cliente.
    std::thread hilo([&servidor] { servidor.listen_after_bind(); });
    servidor.wait_until_ready();

    httplib::Client cliente(kDireccionLocal, puerto);
    probarApi(cliente);
    probarArchivosDeLaInterfaz(cliente);
    probarErroresDeInicio(puerto);

    servidor.stop();
    hilo.join();
    return prueba::terminarPruebas();
}
