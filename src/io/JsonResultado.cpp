#include "io/JsonResultado.h"

#include "io/Archivos.h"

namespace routeopt {

using nlohmann::ordered_json;

ordered_json resultadoAJson(const Resultado& resultado, const std::string& idInstancia) {
    ordered_json salida;
    salida["instancia"] = idInstancia;
    salida["algoritmo"] = aTexto(resultado.algoritmo);
    salida["estado"] = aTexto(resultado.estado);
    salida["ruta"] = resultado.ruta.empty() ? ordered_json(nullptr) : ordered_json(resultado.ruta);
    salida["costoTotal"] = resultado.costoTotal ? ordered_json(*resultado.costoTotal) : ordered_json(nullptr);

    if (resultado.metricas) {
        const Metricas& m = *resultado.metricas;
        ordered_json metricas;
        metricas["tiempoMs"] = m.tiempoMs;
        metricas["memoriaBytes"] = m.memoriaBytes;
        metricas["operaciones"] = m.operaciones;
        metricas["estadosProcesados"] =
            m.estadosProcesados ? ordered_json(*m.estadosProcesados) : ordered_json(nullptr);
        salida["metricas"] = metricas;
    } else {
        salida["metricas"] = nullptr;
    }

    salida["mensaje"] = resultado.mensaje.empty() ? ordered_json(nullptr) : ordered_json(resultado.mensaje);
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
