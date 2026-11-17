#pragma once

// Servidor HTTP local de RouteOpt (ver docs/IMPLEMENTACION.md, sección 11): atiende la API y
// entrega los archivos de la interfaz web. Es una capa delgada sobre cpp-httplib; la lógica de la
// API está en api/Api.

#include <iosfwd>
#include <string>

// Declaración anticipada: evita incluir aquí la cabecera de cpp-httplib, que es muy grande.
namespace httplib {
class Server;
}

namespace routeopt {

constexpr int kPuertoPorDefecto = 8080;
constexpr int kPuertoMaximo = 65535;
constexpr const char* kCarpetaWebPorDefecto = "web";
// Solo se aceptan conexiones de la propia computadora.
constexpr const char* kDireccionLocal = "127.0.0.1";

// Registra en el servidor las rutas de la API (GET /api/health y POST /api/ejecuciones) y los
// archivos de `carpetaWeb`, que se entregan desde la raíz ("/" es index.html).
// Lanza std::runtime_error si la carpeta no existe.
void configurarServidor(httplib::Server& servidor, const std::string& carpetaWeb);

// Atiende solicitudes en http://127.0.0.1:<puerto> hasta que se interrumpe con Ctrl+C.
// Lanza std::runtime_error si la carpeta no existe o el puerto no se puede abrir.
void iniciarServidor(const std::string& carpetaWeb, int puerto, std::ostream& salida);

}  // namespace routeopt
