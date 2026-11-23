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
using prueba::contiene;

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
    COMPROBAR(contiene(e.salida, "Recomendación:\n  Backtracking: Instancia pequeña (hasta 10 clientes)"));
    COMPROBAR(!contiene(e.salida, "guardados"));  // Sin --salida no se escribe ningún archivo.
}

void probarResolverConSalida() {
    const std::string archivo = kDirTemporal + "resultados_heldkarp.json";
    std::filesystem::remove(archivo);  // Asegura que el archivo lo escribe esta ejecución.

    const Ejecucion e = ejecutar({"resolver", kEjemplo, "--algoritmo", "heldkarp", "--salida", archivo});
    COMPROBAR(e.codigo == kSalidaExito);
    COMPROBAR(contiene(e.salida, "Resultados guardados en " + archivo));
    // Solo se ejecutó el algoritmo pedido. Backtracking sí aparece, pero solo en la recomendación.
    COMPROBAR(!contiene(e.salida, "PrimDfs"));
    COMPROBAR(!contiene(e.salida, "NearestNeighbor"));
    COMPROBAR(!contiene(e.salida, "Backtracking  "));  // Sin fila en la tabla.
    COMPROBAR(contiene(e.salida, "Recomendación:\n  Backtracking:"));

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

void probarAlgoritmoRecomendado() {
    // Instancia pequeña: se ejecuta solo Backtracking.
    const std::string archivo = kDirTemporal + "resultados_recomendado.json";
    std::filesystem::remove(archivo);
    const Ejecucion pequena = ejecutar({"resolver", kEjemplo, "--algoritmo", "recomendado", "--salida", archivo});
    COMPROBAR(pequena.codigo == kSalidaExito);
    COMPROBAR(contiene(pequena.salida, "Rutas:\n  Backtracking: ALM -> C1 -> C3 -> C2 -> ALM"));
    COMPROBAR(!contiene(pequena.salida, "HeldKarp"));
    // El archivo de salida conserva su formato: la lista de resultados, sin la recomendación.
    const nlohmann::json json = nlohmann::json::parse(leerArchivoTexto(archivo));
    COMPROBAR(json.is_array() && json.size() == 1);
    COMPROBAR(json[0]["algoritmo"] == "Backtracking");
    COMPROBAR(!json[0].contains("recomendacion"));

    // Instancia mediana (13 clientes, creada por probarResultadosEsperadosNoSonErrores): Held-Karp.
    const Ejecucion mediana = ejecutar({"resolver", kDirTemporal + "prueba_n13.json", "--algoritmo", "recomendado"});
    COMPROBAR(mediana.codigo == kSalidaExito);
    COMPROBAR(contiene(mediana.salida, "HeldKarp   Completado"));
    COMPROBAR(contiene(mediana.salida, "Recomendación:\n  HeldKarp: Instancia mediana (de 11 a 20 clientes)"));
    COMPROBAR(!contiene(mediana.salida, "LimiteExcedido"));

    // Instancia grande (25 clientes): Nearest Neighbor, y con todos los algoritmos los exactos no se ejecutan.
    const std::string grande = kDirTemporal + "prueba_n25.json";
    COMPROBAR(ejecutar({"generar", "--clientes", "25", "--semilla", "1", "--salida", grande}).codigo == kSalidaExito);
    const Ejecucion recomendado = ejecutar({"resolver", grande, "--algoritmo", "recomendado"});
    COMPROBAR(recomendado.codigo == kSalidaExito);
    COMPROBAR(contiene(recomendado.salida, "NearestNeighbor  Completado"));
    COMPROBAR(contiene(recomendado.salida, "Recomendación:\n  NearestNeighbor: Instancia grande (más de 20 clientes)"));
    COMPROBAR(!contiene(recomendado.salida, "LimiteExcedido"));
}

void probarErroresDeUso() {
    struct Caso {
        std::vector<std::string> argumentos;
        std::string mensajeEsperado;
    };
    const std::vector<Caso> casos{
        // sin modo, modo desconocido y resolver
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
        {{"resolver", kEjemplo, "--repeticiones", "3"}, "Opción desconocida '--repeticiones'"},  // Es de experimento.
        // generar
        {{"generar", "--semilla", "1", "--salida", "x.json"}, "Falta la opción --clientes"},
        {{"generar", "--clientes", "5", "--salida", "x.json"}, "Falta la opción --semilla"},
        {{"generar", "--clientes", "5", "--semilla", "1"}, "Falta la opción --salida"},
        {{"generar", "--clientes", "0", "--semilla", "1", "--salida", "x.json"}, "--clientes debe ser al menos 1"},
        {{"generar", "--clientes", "-3", "--semilla", "1", "--salida", "x.json"}, "número entero: '-3'"},
        {{"generar", "--clientes", "cinco", "--semilla", "1", "--salida", "x.json"}, "número entero: 'cinco'"},
        {{"generar", "--clientes", "5", "--semilla", "1.5", "--salida", "x.json"}, "--semilla debe ser un número entero"},
        {{"generar", "--clientes", "99999999999999999999999", "--semilla", "1", "--salida", "x.json"}, "demasiado grande"},
        {{"generar", "--clientes", "5", "--semilla", "1", "--salida", "carpeta/"}, "debe terminar en un nombre de archivo"},
        {{"generar", "x.json", "--clientes", "5", "--semilla", "1", "--salida", "y.json"}, "Argumento de más: 'x.json'"},
        {{"generar", "--algoritmo", "todos"}, "Opción desconocida '--algoritmo'"},
        // experimento
        {{"experimento"}, "Falta la carpeta de instancias"},
        {{"experimento", "a", "b"}, "Argumento de más: 'b'"},
        {{"experimento", "a", "--repeticiones", "0"}, "--repeticiones debe ser al menos 1"},
        {{"experimento", "a", "--repeticiones", "tres"}, "número entero: 'tres'"},
        // servidor (estos casos fallan antes de abrir el puerto)
        {{"servidor", "web"}, "Argumento de más: 'web'"},
        {{"servidor", "--puerto"}, "Falta el valor de --puerto"},
        {{"servidor", "--puerto", "0"}, "--puerto debe ser al menos 1"},
        {{"servidor", "--puerto", "65536"}, "--puerto debe ser como máximo 65535"},
        {{"servidor", "--puerto", "ochenta"}, "número entero: 'ochenta'"},
        {{"servidor", "--salida", "x.json"}, "Opción desconocida '--salida'"},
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

    // Servidor con una carpeta de interfaz inexistente: falla antes de abrir el puerto.
    const Ejecucion sinInterfaz = ejecutar({"servidor", "--web", kDirTemporal + "no_existe"});
    COMPROBAR(sinInterfaz.codigo == kSalidaError);
    COMPROBAR(contiene(sinInterfaz.errores, "La carpeta de la interfaz"));
    COMPROBAR(contiene(sinInterfaz.errores, "no existe"));
    COMPROBAR(!contiene(sinInterfaz.errores, "Uso:"));
    COMPROBAR(sinInterfaz.salida.empty());

    // No se puede escribir la salida: la ruta pedida es una carpeta existente.
    const Ejecucion salida = ejecutar({"resolver", kEjemplo, "--algoritmo", "nearest", "--salida", kDirTemporal});
    COMPROBAR(salida.codigo == kSalidaError);
    COMPROBAR(contiene(salida.errores, "Error:"));
}

void probarGenerar() {
    const std::string archivo = kDirTemporal + "final_n0005_s1.json";
    std::filesystem::remove(archivo);
    const std::vector<std::string> argumentos{"generar", "--clientes", "5", "--semilla", "1", "--salida", archivo};

    const Ejecucion e = ejecutar(argumentos);
    COMPROBAR(e.codigo == kSalidaExito);
    COMPROBAR(e.errores.empty());
    COMPROBAR(contiene(e.salida, "Instancia final_n0005_s1 generada (5 clientes, semilla 1)"));

    // El id es el nombre del archivo; la matriz no se guarda porque se recalcula al cargar.
    const Instancia instancia = cargarInstancia(archivo);
    COMPROBAR(instancia.id == "final_n0005_s1");
    COMPROBAR(instancia.grafo.numClientes() == 5);
    COMPROBAR(instancia.semilla && *instancia.semilla == 1);
    const std::string contenido = leerArchivoTexto(archivo);
    COMPROBAR(!contiene(contenido, "matrizDistancias"));

    // Generar de nuevo con la misma semilla produce exactamente el mismo archivo.
    COMPROBAR(ejecutar(argumentos).codigo == kSalidaExito);
    COMPROBAR(leerArchivoTexto(archivo) == contenido);
}

void probarExperimento() {
    // Carpeta con dos instancias generadas con el propio programa.
    const std::string carpeta = kDirTemporal + "experimento/";
    std::filesystem::remove_all(carpeta);
    COMPROBAR(ejecutar({"generar", "--clientes", "3", "--semilla", "1", "--salida", carpeta + "inst_n3.json"}).codigo ==
              kSalidaExito);
    COMPROBAR(ejecutar({"generar", "--clientes", "4", "--semilla", "2", "--salida", carpeta + "inst_n4.json"}).codigo ==
              kSalidaExito);

    const std::string archivo = kDirTemporal + "experimento.json";
    std::filesystem::remove(archivo);
    const Ejecucion e = ejecutar({"experimento", carpeta, "--repeticiones", "2", "--salida", archivo});
    COMPROBAR(e.codigo == kSalidaExito);
    COMPROBAR(e.errores.empty());
    COMPROBAR(contiene(e.salida, "Experimento: 2 instancias"));
    COMPROBAR(contiene(e.salida, "2 repeticiones por algoritmo"));
    COMPROBAR(contiene(e.salida, "inst_n3"));
    COMPROBAR(contiene(e.salida, "Desv. %"));
    COMPROBAR(contiene(e.salida, "Resultados guardados en " + archivo));

    const nlohmann::json json = nlohmann::json::parse(leerArchivoTexto(archivo));
    COMPROBAR(json.is_array() && json.size() == 8);  // 2 instancias x 4 algoritmos.
    COMPROBAR(json[0]["instancia"] == "inst_n3");
    COMPROBAR(json[0]["algoritmo"] == "Backtracking");
    COMPROBAR(json[0]["clientes"] == 3);
    COMPROBAR(json[0]["repeticiones"] == 2);
    COMPROBAR(json[0]["tipoReferencia"] == "optimo");
    COMPROBAR(json[1]["desviacionPct"] == 0.0);  // Held-Karp es el óptimo.
    COMPROBAR(json[7]["instancia"] == "inst_n4");

    // Sin --repeticiones se usan 5.
    const Ejecucion porDefecto = ejecutar({"experimento", carpeta});
    COMPROBAR(porDefecto.codigo == kSalidaExito);
    COMPROBAR(contiene(porDefecto.salida, "5 repeticiones por algoritmo"));

    // Errores de carpeta: no son errores de uso (código 1, sin el modo de uso).
    const Ejecucion inexistente = ejecutar({"experimento", kDirTemporal + "no_existe"});
    COMPROBAR(inexistente.codigo == kSalidaError);
    COMPROBAR(contiene(inexistente.errores, "no existe"));
    COMPROBAR(!contiene(inexistente.errores, "Uso:"));

    escribirArchivoTexto(carpeta + "mal.json", "{ ");
    const Ejecucion conArchivoMalo = ejecutar({"experimento", carpeta});
    COMPROBAR(conArchivoMalo.codigo == kSalidaError);
    COMPROBAR(contiene(conArchivoMalo.errores, "No se pudo cargar 'mal.json'"));
}

void probarAyuda() {
    for (const char* modo : {"ayuda", "--help", "-h"}) {
        const Ejecucion e = ejecutar({modo});
        COMPROBAR(e.codigo == kSalidaExito);
        COMPROBAR(contiene(e.salida, "Uso:"));
        COMPROBAR(contiene(e.salida, "routeopt resolver"));
        COMPROBAR(contiene(e.salida, "routeopt experimento"));
        COMPROBAR(contiene(e.salida, "routeopt generar"));
        COMPROBAR(contiene(e.salida, "routeopt servidor"));
        COMPROBAR(e.errores.empty());
    }
}

}  // namespace

int main() {
    std::filesystem::create_directories(kDirTemporal);
    probarResolverTodos();
    probarResolverConSalida();
    probarResultadosEsperadosNoSonErrores();
    probarAlgoritmoRecomendado();
    probarErroresDeUso();
    probarErroresDeArchivo();
    probarGenerar();
    probarExperimento();
    probarAyuda();
    return prueba::terminarPruebas();
}
