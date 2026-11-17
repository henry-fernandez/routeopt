#pragma once

// Lógica de la API HTTP (ver docs/IMPLEMENTACION.md, sección 11).
//
// No depende de la biblioteca HTTP: recibe el cuerpo de la solicitud como texto y devuelve el código
// de estado y el cuerpo de la respuesta. Así se puede probar directamente, sin abrir un puerto.
// La capa HTTP está en api/Servidor.

#include <string>

namespace routeopt {

struct RespuestaApi {
    int codigoHttp = 200;
    std::string cuerpo;  // Siempre JSON.
};

// POST /api/ejecuciones. El cuerpo es un objeto JSON con:
//   - "instancia": una instancia en el formato de entrada (sección 5);
//   - "algoritmos": opcional, lista de nombres (backtracking, heldkarp, primdfs, nearest). Si falta,
//     se ejecutan los cuatro.
//
// Respuesta 200: {"instancia", "clientes", "recomendacion", "resultados"}, donde cada resultado es
// un registro de experimento (sección 9) medido una sola vez.
// Respuesta 400: {"errores": [...]} con todos los problemas de la solicitud.
// Respuesta 500: {"errores": [...]} ante un fallo inesperado.
// Nunca lanza excepciones.
RespuestaApi procesarEjecucion(const std::string& cuerpoSolicitud);

// GET /api/health: {"estado": "ok"}.
RespuestaApi procesarSalud();

// Cuerpo {"errores": [mensaje]} para los errores que detecta la capa HTTP (ruta inexistente, etc.).
std::string cuerpoDeError(const std::string& mensaje);

}  // namespace routeopt
