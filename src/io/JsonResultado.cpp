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
    // Se parte de una lista vacía para que, sin resultados, el archivo tenga [] y no null.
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

ordered_json registroAJson(const RegistroExperimento& registro) {
    ordered_json salida = resultadoAJson(registro.resultado, registro.instancia);
    salida["clientes"] = registro.clientes;
    salida["repeticiones"] = registro.repeticiones;

    if (registro.tipoReferencia.empty()) {
        salida["tipoReferencia"] = nullptr;
    } else {
        salida["tipoReferencia"] = registro.tipoReferencia;
    }

    if (registro.costoReferencia) {
        salida["costoReferencia"] = *registro.costoReferencia;
    } else {
        salida["costoReferencia"] = nullptr;
    }

    if (registro.desviacionPct) {
        salida["desviacionPct"] = *registro.desviacionPct;
    } else {
        salida["desviacionPct"] = nullptr;
    }
    return salida;
}

void guardarExperimento(const std::vector<RegistroExperimento>& registros, const std::string& rutaArchivo) {
    ordered_json lista = ordered_json::array();
    for (const RegistroExperimento& registro : registros) {
        lista.push_back(registroAJson(registro));
    }
    escribirArchivoTexto(rutaArchivo, lista.dump(2) + "\n");
}

}  // namespace routeopt
