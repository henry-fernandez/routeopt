#pragma once

// Contrato de salida JSON de los resultados (ver docs/IMPLEMENTACION.md, sección 9).
// Se usa ordered_json para conservar el orden de los campos del contrato.

#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "core/Modelo.h"
#include "experiments/Experimento.h"  // Solo por la estructura RegistroExperimento.

namespace routeopt {

// Los campos sin valor (ruta, costoTotal, metricas, estadosProcesados, mensaje) se escriben como null.
nlohmann::ordered_json resultadoAJson(const Resultado& resultado, const std::string& idInstancia);
nlohmann::ordered_json resultadosAJson(const std::vector<Resultado>& resultados, const std::string& idInstancia);

void guardarResultados(const std::vector<Resultado>& resultados, const std::string& idInstancia,
                       const std::string& rutaArchivo);

// Registro de experimento: los campos de resultadoAJson() y después clientes, repeticiones,
// tipoReferencia, costoReferencia y desviacionPct (null cuando no corresponden).
nlohmann::ordered_json registroAJson(const RegistroExperimento& registro);

void guardarExperimento(const std::vector<RegistroExperimento>& registros, const std::string& rutaArchivo);

}  // namespace routeopt
