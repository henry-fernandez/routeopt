#include "io/JsonResultado.h"

#include "io/Archivos.h"

namespace routeopt {

using nlohmann::ordered_json;

ordered_json resultadoAJson(const Resultado& resultado, const std::string& idInstancia) {
    ordered_json salida;
    salida["instancia"] = idInstancia;
    salida["algoritmo"] = aTexto(resultado.algoritmo);
    salida["estado"] = aTexto(resultado.estado);

    if (resultado.ruta.empty()) {
        salida["ruta"] = nullptr;
    } else {
        salida["ruta"] = resultado.ruta;
    }

    if (resultado.costoTotal) {
        salida["costoTotal"] = *resultado.costoTotal;
    } else {
        salida["costoTotal"] = nullptr;
    }

    if (resultado.metricas) {
        const Metricas& m = *resultado.metricas;
        ordered_json metricas;
        metricas["tiempoMs"] = m.tiempoMs;
        metricas["memoriaBytes"] = m.memoriaBytes;
        metricas["operaciones"] = m.operaciones;
        if (m.estadosProcesados) {
            metricas["estadosProcesados"] = *m.estadosProcesados;
        } else {
            metricas["estadosProcesados"] = nullptr;
        }
        salida["metricas"] = metricas;
    } else {
        salida["metricas"] = nullptr;
    }

    if (resultado.mensaje.empty()) {
        salida["mensaje"] = nullptr;
    } else {
        salida["mensaje"] = resultado.mensaje;
    }
    return salida;
}

ordered_json resultadosAJson(const std::vector<Resultado>& resultados, const std::string& idInstancia) {
    ordered_json lista = ordered_json::array();
    for (const Resultado& resultado : resultados) {
        lista.push_back(resultadoAJson(resultado, idInstancia));
    }
    return lista;
}

void guardarResultados(const std::vector<Resultado>& resultados, const std::string& idInstancia,
                       const std::string& rutaArchivo) {
    escribirArchivoTexto(rutaArchivo, resultadosAJson(resultados, idInstancia).dump(2) + "\n");
}

}  // namespace routeopt
