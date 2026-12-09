#include "api/Servidor.h"

#include <atomic>
#include <csignal>
#include <cstddef>
#include <filesystem>
#include <mutex>
#include <ostream>
#include <stdexcept>

#include <httplib/httplib.h>

#include "api/Api.h"

namespace routeopt {

namespace {

const char* const kTipoJson = "application/json; charset=utf-8";
const char* const kTipoTexto = "text/plain; charset=utf-8";

// Tamaño máximo del cuerpo de una solicitud. Una instancia de 500 clientes con su matriz ocupa
// unos 5 MB.
constexpr std::size_t kMaxBytesSolicitud = 16 * 1024 * 1024;

constexpr int kHttpNoEncontrado = 404;
constexpr int kHttpCuerpoDemasiadoGrande = 413;

void responder(httplib::Response& respuesta, const RespuestaApi& resultado) {
    respuesta.status = resultado.codigoHttp;
    respuesta.set_content(resultado.cuerpo, kTipoJson);
}

bool esRutaDeApi(const std::string& ruta) {
    return ruta.rfind("/api/", 0) == 0;  // ¿Empieza con "/api/"?
}

// Servidor en ejecución, para detenerlo al recibir Ctrl+C. atomic: la señal se atiende en otro hilo.
std::atomic<httplib::Server*> servidorActivo{nullptr};

void detenerPorSenal(int) {
    httplib::Server* servidor = servidorActivo.load();
    if (servidor != nullptr) {
        servidor->stop();
    }
}

}  // namespace

void configurarServidor(httplib::Server& servidor, const std::string& carpetaWeb) {
    if (!std::filesystem::is_directory(carpetaWeb) || !servidor.set_mount_point("/", carpetaWeb)) {
        throw std::runtime_error("La carpeta de la interfaz '" + carpetaWeb + "' no existe");
    }

#ifdef _WIN32
    // Por defecto cpp-httplib permite reutilizar la dirección, y en Windows eso deja que dos
    // programas escuchen en el mismo puerto. Con uso exclusivo, un puerto ocupado es un error claro.
    servidor.set_socket_options([](socket_t conexion) {
        httplib::set_socket_opt(conexion, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, 1);
    });
#else
    // En Linux y macOS cpp-httplib activa también SO_REUSEPORT, que permite lo mismo. Solo se
    // mantiene SO_REUSEADDR, para poder reiniciar el servidor sin esperar a que se libere el puerto.
    servidor.set_socket_options([](socket_t conexion) {
        httplib::set_socket_opt(conexion, SOL_SOCKET, SO_REUSEADDR, 1);
    });
#endif

    servidor.set_payload_max_length(kMaxBytesSolicitud);
    // El navegador comprueba siempre si los archivos de la interfaz cambiaron.
    servidor.set_default_headers({{"Cache-Control", "no-cache"}});

    servidor.Get("/api/health", [](const httplib::Request&, httplib::Response& respuesta) {
        responder(respuesta, procesarSalud());
    });
    servidor.Post("/api/ejecuciones", [](const httplib::Request& solicitud, httplib::Response& respuesta) {
        responder(respuesta, procesarEjecucion(solicitud.body));
    });

    // Se llama con toda respuesta de error (código 400 o mayor). Las que vienen de la API ya traen
    // su cuerpo; aquí se completan las que genera la biblioteca, como una ruta inexistente.
    servidor.set_error_handler([](const httplib::Request& solicitud, httplib::Response& respuesta) {
        if (!respuesta.body.empty()) {
            return;
        }
        std::string mensaje = "Error HTTP " + std::to_string(respuesta.status);
        if (respuesta.status == kHttpNoEncontrado) {
            mensaje = "No existe " + solicitud.method + " " + solicitud.path;
        } else if (respuesta.status == kHttpCuerpoDemasiadoGrande) {
            mensaje = "La solicitud supera el tamaño máximo permitido";
        }
        if (esRutaDeApi(solicitud.path)) {
            respuesta.set_content(cuerpoDeError(mensaje), kTipoJson);
        } else {
            respuesta.set_content(mensaje + "\n", kTipoTexto);
        }
    });
}

void iniciarServidor(const std::string& carpetaWeb, int puerto, std::ostream& salida) {
    httplib::Server servidor;
    configurarServidor(servidor, carpetaWeb);

    // Una línea por cada llamada a la API. Las solicitudes se atienden en varios hilos, así que el
    // candado evita que dos líneas se mezclen.
    std::mutex candado;
    servidor.set_logger([&salida, &candado](const httplib::Request& solicitud, const httplib::Response& respuesta) {
        if (!esRutaDeApi(solicitud.path)) {
            return;
        }
        const std::lock_guard<std::mutex> bloqueo(candado);
        salida << solicitud.method << ' ' << solicitud.path << " -> " << respuesta.status << std::endl;
    });

    if (!servidor.bind_to_port(kDireccionLocal, puerto)) {
        throw std::runtime_error("No se pudo abrir el puerto " + std::to_string(puerto) + " en " + kDireccionLocal +
                                 ": puede estar en uso por otro programa (pruebe otro con --puerto)");
    }
    salida << "RouteOpt en http://" << kDireccionLocal << ':' << puerto << " (interfaz: carpeta '" << carpetaWeb
           << "')\nCtrl+C para detener el servidor.\n";
    salida.flush();

    // Ctrl+C detiene el servidor de forma ordenada en lugar de cortar el programa.
    servidorActivo = &servidor;
    const auto manejadorAnterior = std::signal(SIGINT, detenerPorSenal);
    const bool terminoBien = servidor.listen_after_bind();  // Vuelve cuando el servidor se detiene.
    std::signal(SIGINT, manejadorAnterior);
    servidorActivo = nullptr;

    if (!terminoBien) {
        throw std::runtime_error("El servidor se detuvo por un error de red");
    }
    salida << "Servidor detenido.\n";
}

}  // namespace routeopt
