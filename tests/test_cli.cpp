// Pruebas de la línea de comandos: se llama a ejecutarLineaDeComandos() con los mismos argumentos
// que recibiría routeopt y se revisan el código de salida, la consola y el JSON generado.

#include <cmath>
#include <filesystem>
#include <sstream>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "Comprobar.h"
#include "GrafosAleatorios.h"
#include "cli/LineaDeComandos.h"
#include "core/Modelo.h"
#include "io/Archivos.h"
#include "io/JsonInstancia.h"

using namespace routeopt;

namespace {

const std::string kDirInstancias = std::string(ROUTEOPT_DIR_FUENTE) + "/data/instancias/";
// Los archivos que generan las pruebas quedan dentro de build/, nunca en el código fuente.
const std::string kDirTemporal = std::string(ROUTEOPT_DIR_COMPILACION) + "/salida_test_cli/";
const std::string kEjemplo = kDirInstancias + "ejemplo_n3.json";

struct Ejecucion {
    int codigo = -1;
    std::string salida;
    std::string errores;
};

Ejecucion ejecutar(const std::vector<std::string>& argumentos) {
    std::ostringstream salida;
    std::ostringstream errores;
    Ejecucion ejecucion;
    ejecucion.codigo = ejecutarLineaDeComandos(argumentos, salida, errores);
    ejecucion.salida = salida.str();
    ejecucion.errores = errores.str();
    return ejecucion;
}

bool contiene(const std::string& texto, const std::string& fragmento) {
    return texto.find(fragmento) != std::string::npos;
}

void probarResolverTodos() {
    const Ejecucion e = ejecutar({"resolver", kEjemplo});
    COMPROBAR(e.codigo == kSalidaExito);
    COMPROBAR(e.errores.empty());
    COMPROBAR(contiene(e.salida, "Instancia: ejemplo_n3 (3 clientes, distancias en unidades)"));
    for (const char* nombre : {"Backtracking", "HeldKarp", "PrimDfs", "NearestNeighbor"}) {
        COMPROBAR(contiene(e.salida, nombre));
    }
    COMPROBAR(contiene(e.salida, "30.6899"));
    // Prim + DFS y Nearest Neighbor dan [0, 2, 3, 1, 0], que se muestra con los ids de la instancia.
    COMPROBAR(contiene(e.salida, "PrimDfs: ALM -> C2 -> C3 -> C1 -> ALM"));
    COMPROBAR(contiene(e.salida, "como máximo 2 veces el óptimo"));
    COMPROBAR(!contiene(e.salida, "guardados"));  // Sin --salida no se escribe ningún archivo.
}

void probarResolverConSalida() {
    const std::string archivo = kDirTemporal + "resultados_heldkarp.json";
    std::filesystem::remove(archivo);  // Asegura que el archivo lo escribe esta ejecución.

    const Ejecucion e = ejecutar({"resolver", kEjemplo, "--algoritmo", "heldkarp", "--salida", archivo});
    COMPROBAR(e.codigo == kSalidaExito);
    COMPROBAR(contiene(e.salida, "Resultados guardados en " + archivo));
    COMPROBAR(!contiene(e.salida, "Backtracking"));  // Solo se ejecutó el algoritmo pedido.

    const nlohmann::json json = nlohmann::json::parse(leerArchivoTexto(archivo));
    COMPROBAR(json.is_array() && json.size() == 1);
    COMPROBAR(json[0]["instancia"] == "ejemplo_n3");
    COMPROBAR(json[0]["algoritmo"] == "HeldKarp");
    COMPROBAR(json[0]["estado"] == "Completado");
    COMPROBAR(std::fabs(json[0]["costoTotal"].get<double>() - 30.6899) < 1e-4);
    COMPROBAR(json[0]["metricas"]["estadosProcesados"] == 12);
    COMPROBAR(json[0]["mensaje"].is_null());
}

void probarResultadosEsperadosNoSonErrores() {
    // Asimétrica: Prim + DFS no aplica, pero eso no es un error del programa.
    const Ejecucion asimetrica = ejecutar({"resolver", kDirInstancias + "asimetrica_n4.json"});
    COMPROBAR(asimetrica.codigo == kSalidaExito);
    COMPROBAR(contiene(asimetrica.salida, "NoAplicable"));
    COMPROBAR(contiene(asimetrica.salida, "La matriz es asimétrica"));
    COMPROBAR(contiene(asimetrica.salida, "NearestNeighbor: ALM -> C4 -> C3 -> C2 -> C1 -> ALM"));
    COMPROBAR(contiene(asimetrica.salida, "19.0000"));

    // 13 clientes: Backtracking supera su límite, tampoco es un error.
    Instancia grande;
    grande.id = "prueba_n13";
    grande.unidadDistancia = "unidades";
    grande.tipoCoordenadas = TipoCoordenadas::Ninguna;
    grande.grafo = prueba::grafoAleatorio(13, 1, true);
    for (std::size_t i = 0; i <= 13; ++i) {
        grande.ubicaciones.push_back({i == 0 ? "ALM" : "C" + std::to_string(i), "Lugar", std::nullopt});
    }
    const std::string archivo = kDirTemporal + "prueba_n13.json";
    guardarInstancia(grande, archivo, true);
    const Ejecucion limite = ejecutar({"resolver", archivo, "--algoritmo", "backtracking"});
    COMPROBAR(limite.codigo == kSalidaExito);
    COMPROBAR(contiene(limite.salida, "LimiteExcedido"));
    COMPROBAR(contiene(limite.salida, "13 clientes"));
}

void probarErroresDeUso() {
    struct Caso {
        std::vector<std::string> argumentos;
        std::string mensajeEsperado;
    };
    const std::vector<Caso> casos{
        {{}, "Falta el modo de ejecución"},
        {{"optimizar"}, "Modo desconocido 'optimizar'"},
        {{"resolver"}, "Falta el archivo de la instancia"},
        {{"resolver", kEjemplo, "--algoritmo"}, "Falta el valor de --algoritmo"},
        {{"resolver", kEjemplo, "--salida", "--algoritmo", "todos"}, "Falta el valor de --salida"},
        {{"resolver", kEjemplo, "--salida", ""}, "Falta el valor de --salida"},
        {{"resolver", kEjemplo, "--algoritmo", "dijkstra"}, "Algoritmo desconocido 'dijkstra'"},
        {{"resolver", kEjemplo, "--algoritmo", "HeldKarp"}, "Algoritmo desconocido"},  // Distingue mayúsculas.
        {{"resolver", kEjemplo, "--formato", "csv"}, "Opción desconocida '--formato'"},
        {{"resolver", kEjemplo, "--algoritmo", "todos", "--algoritmo", "nearest"}, "--algoritmo está repetida"},
        {{"resolver", kEjemplo, "otra.json"}, "Argumento de más: 'otra.json'"},
    };
    for (const Caso& caso : casos) {
        const Ejecucion e = ejecutar(caso.argumentos);
        COMPROBAR(e.codigo == kSalidaUsoIncorrecto);
        COMPROBAR(contiene(e.errores, caso.mensajeEsperado));
        COMPROBAR(contiene(e.errores, "Uso:"));
        COMPROBAR(e.salida.empty());  // No se ejecutó nada.
        if (!contiene(e.errores, caso.mensajeEsperado)) {
            std::cerr << "  mensaje obtenido: " << e.errores << '\n';
        }
    }
}

void probarErroresDeArchivo() {
    const Ejecucion inexistente = ejecutar({"resolver", kDirTemporal + "no_existe.json"});
    COMPROBAR(inexistente.codigo == kSalidaError);
    COMPROBAR(contiene(inexistente.errores, "No se pudo abrir el archivo"));
    COMPROBAR(!contiene(inexistente.errores, "Uso:"));  // No es un problema de argumentos.

    const std::string malFormado = kDirTemporal + "mal_formado.json";
    escribirArchivoTexto(malFormado, "{ \"id\": ");
    const Ejecucion json = ejecutar({"resolver", malFormado});
    COMPROBAR(json.codigo == kSalidaError);
    COMPROBAR(contiene(json.errores, "JSON mal formado"));

    // Se informan todos los errores de la instancia, no solo el primero.
    const std::string invalida = kDirTemporal + "invalida.json";
    escribirArchivoTexto(invalida,
                         R"({"id": "", "unidadDistancia": "millas", "tipoCoordenadas": "ninguna",
                             "ubicaciones": [{"id": "ALM", "nombre": "A"}, {"id": "C1", "nombre": "B"}],
                             "matrizDistancias": [[0, 1], [1, 0]]})");
    const Ejecucion instancia = ejecutar({"resolver", invalida});
    COMPROBAR(instancia.codigo == kSalidaError);
    COMPROBAR(contiene(instancia.errores, "Instancia inválida"));
    COMPROBAR(contiene(instancia.errores, "unidadDistancia debe ser"));
    COMPROBAR(contiene(instancia.errores, "La instancia no tiene identificador"));
    COMPROBAR(instancia.salida.empty());

    // No se puede escribir la salida: la ruta pedida es una carpeta existente.
    const Ejecucion salida = ejecutar({"resolver", kEjemplo, "--algoritmo", "nearest", "--salida", kDirTemporal});
    COMPROBAR(salida.codigo == kSalidaError);
    COMPROBAR(contiene(salida.errores, "Error:"));
}

void probarAyuda() {
    for (const char* modo : {"ayuda", "--help", "-h"}) {
        const Ejecucion e = ejecutar({modo});
        COMPROBAR(e.codigo == kSalidaExito);
        COMPROBAR(contiene(e.salida, "Uso:"));
        COMPROBAR(contiene(e.salida, "routeopt resolver"));
        COMPROBAR(e.errores.empty());
    }
}

}  // namespace

int main() {
    std::filesystem::create_directories(kDirTemporal);
    probarResolverTodos();
    probarResolverConSalida();
    probarResultadosEsperadosNoSonErrores();
    probarErroresDeUso();
    probarErroresDeArchivo();
    probarAyuda();
    return prueba::terminarPruebas();
}
