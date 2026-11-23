// Pruebas del generador de instancias, de la carga de carpetas y del motor de experimentos.

#include <cmath>
#include <filesystem>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

#include "Comprobar.h"
#include "algorithms/Algoritmos.h"
#include "core/Modelo.h"
#include "core/Validacion.h"
#include "experiments/Experimento.h"
#include "experiments/Generador.h"
#include "io/Archivos.h"
#include "io/JsonInstancia.h"
#include "io/JsonResultado.h"

using namespace routeopt;
using prueba::contiene;

namespace {

const std::string kDirInstancias = std::string(ROUTEOPT_DIR_FUENTE) + "/data/instancias/";
// Los archivos que generan las pruebas quedan dentro de build/, nunca en el código fuente.
const std::string kDirTemporal = std::string(ROUTEOPT_DIR_COMPILACION) + "/salida_test_experimentos/";

// Mensaje del error al cargar la carpeta, o vacío si se cargó sin problemas.
std::string errorAlCargar(const std::string& carpeta) {
    try {
        cargarInstanciasDeCarpeta(carpeta);
    } catch (const std::exception& error) {
        return error.what();
    }
    return "";
}

void probarGenerador() {
    const Instancia instancia = generarInstancia(5, 1, "prueba_n5");
    COMPROBAR(instancia.id == "prueba_n5");
    COMPROBAR(instancia.unidadDistancia == "unidades");
    COMPROBAR(instancia.tipoCoordenadas == TipoCoordenadas::Cartesianas);
    COMPROBAR(instancia.semilla && *instancia.semilla == 1);
    COMPROBAR(instancia.ubicaciones.size() == 6);
    COMPROBAR(instancia.grafo.numClientes() == 5);
    COMPROBAR(instancia.ubicaciones[0].id == "ALM");
    COMPROBAR(instancia.ubicaciones[5].id == "C5");
    COMPROBAR(instancia.ubicaciones[5].nombre == "Cliente 5");
    COMPROBAR(validarInstancia(instancia).empty());

    // Coordenadas enteras dentro de [0, 1000].
    for (const Ubicacion& ubicacion : instancia.ubicaciones) {
        const Coordenadas c = *ubicacion.coordenadas;
        COMPROBAR(c.x >= 0.0 && c.x <= 1000.0 && c.y >= 0.0 && c.y <= 1000.0);
        COMPROBAR(c.x == std::floor(c.x) && c.y == std::floor(c.y));
    }

    // Valores fijos de la semilla 1, verificados con una implementación independiente de mt19937_64.
    // Si cambian, las instancias de data/instancias/final/ ya no se podrían reproducir.
    const std::vector<std::vector<double>> esperadas{{695, 793}, {11, 502}, {114, 861},
                                                     {559, 4},   {212, 609}, {894, 435}};
    for (std::size_t i = 0; i < esperadas.size(); ++i) {
        COMPROBAR(instancia.ubicaciones[i].coordenadas->x == esperadas[i][0]);
        COMPROBAR(instancia.ubicaciones[i].coordenadas->y == esperadas[i][1]);
    }
    // El estándar de C++ fija el valor 10000 de un mt19937_64 con su semilla por defecto: si la
    // biblioteca lo cumple, el generador da los mismos números en cualquier compilador.
    std::mt19937_64 motor;
    motor.discard(9999);
    COMPROBAR(motor() == 9981545732273789042ULL);

    // Misma semilla, misma instancia; otra semilla, otra instancia.
    COMPROBAR(instanciaAJson(instancia, false) == instanciaAJson(generarInstancia(5, 1, "prueba_n5"), false));
    COMPROBAR(instanciaAJson(instancia, false) != instanciaAJson(generarInstancia(5, 2, "prueba_n5"), false));

    // Ida y vuelta: se guarda sin matriz y al cargarla se recalcula la misma.
    const std::string archivo = kDirTemporal + "generada.json";
    guardarInstancia(instancia, archivo, false);
    const Instancia recargada = cargarInstancia(archivo);
    COMPROBAR(recargada.grafo.distancias == instancia.grafo.distancias);
    COMPROBAR(recargada.semilla == instancia.semilla);

    bool lanzo = false;
    try {
        generarInstancia(0, 1, "vacia");
    } catch (const std::invalid_argument&) {
        lanzo = true;
    }
    COMPROBAR(lanzo);
}

void probarMediana() {
    COMPROBAR(mediana({7.0}) == 7.0);
    COMPROBAR(mediana({3.0, 1.0, 2.0}) == 2.0);       // Impar: el valor central.
    COMPROBAR(mediana({4.0, 1.0, 3.0, 2.0}) == 2.5);  // Par: promedio de los dos centrales.
    COMPROBAR(mediana({1.0, 1.0, 100.0}) == 1.0);     // Una medición lenta aislada no la mueve.

    bool lanzo = false;
    try {
        mediana({});
    } catch (const std::invalid_argument&) {
        lanzo = true;
    }
    COMPROBAR(lanzo);
}

void probarCargarCarpeta() {
    const std::string carpeta = kDirTemporal + "carpeta/";
    std::filesystem::remove_all(carpeta);
    guardarInstancia(generarInstancia(4, 2, "b_n4"), carpeta + "b_n4.json", false);
    guardarInstancia(generarInstancia(3, 1, "a_n3"), carpeta + "a_n3.json", false);
    escribirArchivoTexto(carpeta + "notas.txt", "no es una instancia");    // Otra extensión: se ignora.
    escribirArchivoTexto(carpeta + "subcarpeta/otra.json", "{}");          // Subcarpeta: se ignora.

    const std::vector<Instancia> instancias = cargarInstanciasDeCarpeta(carpeta);
    COMPROBAR(instancias.size() == 2);
    COMPROBAR(instancias[0].id == "a_n3");  // Ordenadas por nombre de archivo.
    COMPROBAR(instancias[1].id == "b_n4");

    COMPROBAR(contiene(errorAlCargar(kDirTemporal + "no_existe"), "no existe"));

    std::filesystem::create_directories(kDirTemporal + "vacia");
    COMPROBAR(contiene(errorAlCargar(kDirTemporal + "vacia"), "no contiene archivos .json"));

    // Dos archivos con el mismo id: no se podrían distinguir en los resultados.
    const std::string carpetaDuplicada = kDirTemporal + "duplicada/";
    std::filesystem::remove_all(carpetaDuplicada);
    guardarInstancia(generarInstancia(3, 1, "repetida"), carpetaDuplicada + "original.json", false);
    guardarInstancia(generarInstancia(4, 2, "repetida"), carpetaDuplicada + "copia.json", false);
    COMPROBAR(contiene(errorAlCargar(carpetaDuplicada),
                       "Los archivos 'copia.json' y 'original.json' tienen el mismo id 'repetida'"));

    // Un archivo inválido detiene la carga e indica cuál es.
    escribirArchivoTexto(carpeta + "c_mal.json", "{ ");
    const std::string error = errorAlCargar(carpeta);
    COMPROBAR(contiene(error, "No se pudo cargar 'c_mal.json'"));
    COMPROBAR(contiene(error, "JSON mal formado"));
}

void probarExperimento() {
    const std::vector<Instancia> instancias{
        cargarInstancia(kDirInstancias + "ejemplo_n3.json"),
        cargarInstancia(kDirInstancias + "asimetrica_n4.json"),
        generarInstancia(13, 7, "generada_n13"),
    };
    const std::vector<RegistroExperimento> registros = ejecutarExperimento(instancias, 3);
    COMPROBAR(registros.size() == 12);

    // Orden: instancia por instancia y, dentro de cada una, los cuatro algoritmos.
    for (std::size_t k = 0; k < registros.size(); ++k) {
        const RegistroExperimento& registro = registros[k];
        COMPROBAR(registro.instancia == instancias[k / 4].id);
        COMPROBAR(registro.clientes == instancias[k / 4].grafo.numClientes());
        COMPROBAR(registro.resultado.algoritmo == kTodosLosAlgoritmos[k % 4]);
        if (registro.resultado.metricas) {
            COMPROBAR(registro.repeticiones == 3);
            COMPROBAR(registro.resultado.metricas->tiempoMs >= 0.0);
        } else {
            COMPROBAR(registro.repeticiones == 0);  // No se ejecutó: no hay tiempos.
        }
    }

    // ejemplo_n3: los cuatro encuentran el óptimo.
    for (std::size_t k = 0; k < 4; ++k) {
        COMPROBAR(registros[k].tipoReferencia == "optimo");
        COMPROBAR(std::fabs(*registros[k].costoReferencia - 30.6899) < 1e-4);
        COMPROBAR(registros[k].desviacionPct == 0.0);
    }

    // asimetrica_n4: óptimo 14; Prim + DFS no aplica; Nearest Neighbor cuesta 19.
    COMPROBAR(registros[4].costoReferencia == 14.0);
    COMPROBAR(registros[4].desviacionPct == 0.0);
    COMPROBAR(registros[5].desviacionPct == 0.0);
    COMPROBAR(registros[6].resultado.estado == Estado::NoAplicable);
    COMPROBAR(!registros[6].desviacionPct);
    COMPROBAR_CERCANO(*registros[7].desviacionPct, (19.0 - 14.0) / 14.0 * 100.0);

    // generada_n13: Backtracking supera su límite y el óptimo lo da Held-Karp.
    COMPROBAR(registros[8].resultado.estado == Estado::LimiteExcedido);
    COMPROBAR(!registros[8].desviacionPct);
    COMPROBAR(registros[9].tipoReferencia == "optimo");
    COMPROBAR(registros[9].desviacionPct == 0.0);
    COMPROBAR(*registros[10].desviacionPct >= 0.0);
    COMPROBAR(*registros[10].desviacionPct <= 100.0);  // Prim + DFS: como máximo 2 veces el óptimo.
    COMPROBAR(*registros[11].desviacionPct >= 0.0);

    // Registro en JSON: los campos del resultado y después los del experimento, en ese orden.
    const std::string json = registroAJson(registros[7]).dump();
    COMPROBAR(json.rfind(R"({"instancia":"asimetrica_n4","algoritmo":"NearestNeighbor","estado":"Completado",)", 0) == 0);
    COMPROBAR(contiene(json, R"("mensaje":null,"clientes":4,"repeticiones":3,"tipoReferencia":"optimo",)"
                             R"("costoReferencia":14.0,"desviacionPct":35.714)"));
    const auto noAplicable = registroAJson(registros[6]);
    COMPROBAR(noAplicable["metricas"].is_null());
    COMPROBAR(noAplicable["repeticiones"] == 0);
    COMPROBAR(noAplicable["desviacionPct"].is_null());
}

void probarReferenciasEspeciales() {
    // 21 clientes: ningún exacto se ejecuta y la referencia es la mejor ruta encontrada.
    const std::vector<RegistroExperimento> grandes = ejecutarExperimento({generarInstancia(21, 3, "generada_n21")}, 1);
    COMPROBAR(grandes.size() == 4);
    COMPROBAR(grandes[0].tipoReferencia == "mejorConocida");
    COMPROBAR(!grandes[0].desviacionPct);  // Backtracking: LimiteExcedido.
    COMPROBAR(!grandes[1].desviacionPct);  // Held-Karp: LimiteExcedido.
    const double prim = *grandes[2].resultado.costoTotal;
    const double nn = *grandes[3].resultado.costoTotal;
    COMPROBAR(*grandes[2].costoReferencia == std::min(prim, nn));
    COMPROBAR(grandes[2].desviacionPct == 0.0 || grandes[3].desviacionPct == 0.0);

    // Referencia 0 (todas las distancias son 0): no se calcula porcentaje.
    Instancia ceros;
    ceros.id = "ceros";
    ceros.grafo.distancias.assign(3, std::vector<double>(3, 0.0));
    const std::vector<RegistroExperimento> registrosCeros = ejecutarExperimento({ceros}, 1);
    for (const RegistroExperimento& registro : registrosCeros) {
        COMPROBAR(registro.tipoReferencia == "optimo");
        COMPROBAR(registro.costoReferencia == 0.0);
        COMPROBAR(!registro.desviacionPct);
    }

    // Asimétrica con 21 clientes: solo Nearest Neighbor termina, y su costo es la referencia.
    Instancia soloNearest;
    soloNearest.id = "solo_nearest";
    soloNearest.grafo.distancias.assign(22, std::vector<double>(22, 1.0));
    for (std::size_t i = 0; i < 22; ++i) {
        soloNearest.grafo.distancias[i][i] = 0.0;
    }
    soloNearest.grafo.distancias[0][1] = 2.0;  // Asimétrica: Prim + DFS no aplica.
    const std::vector<RegistroExperimento> registrosSoloNearest = ejecutarExperimento({soloNearest}, 1);
    COMPROBAR(registrosSoloNearest[2].resultado.estado == Estado::NoAplicable);
    COMPROBAR(registrosSoloNearest[3].resultado.estado == Estado::Completado);
    COMPROBAR(registrosSoloNearest[3].tipoReferencia == "mejorConocida");
    COMPROBAR(registrosSoloNearest[3].desviacionPct == 0.0);

    bool lanzo = false;
    try {
        ejecutarExperimento({ceros}, 0);
    } catch (const std::invalid_argument&) {
        lanzo = true;
    }
    COMPROBAR(lanzo);
}

void probarRepeticionesYSeleccion() {
    const Instancia instancia = generarInstancia(8, 5, "generada_n8");

    // medirTiempoMs() repite solo la medición y sirve para los cuatro algoritmos.
    for (const Algoritmo algoritmo : kTodosLosAlgoritmos) {
        COMPROBAR(ejecutarAlgoritmo(algoritmo, instancia.grafo).estado == Estado::Completado);
        const double tiempoMs = medirTiempoMs(algoritmo, instancia.grafo);
        COMPROBAR(std::isfinite(tiempoMs) && tiempoMs >= 0.0);
    }

    // Las repeticiones solo cambian el tiempo: la ruta, el costo, los contadores y el mensaje son
    // los de una ejecución directa, con sus comprobaciones.
    const std::vector<RegistroExperimento> registros = ejecutarExperimento({instancia}, 4);
    COMPROBAR(registros.size() == 4);
    for (const RegistroExperimento& registro : registros) {
        const Resultado directo = ejecutarAlgoritmo(registro.resultado.algoritmo, instancia.grafo);
        COMPROBAR(registro.repeticiones == 4);
        COMPROBAR(registro.resultado.estado == Estado::Completado);
        COMPROBAR(registro.resultado.ruta == directo.ruta);
        COMPROBAR(registro.resultado.costoTotal == directo.costoTotal);
        COMPROBAR(registro.resultado.metricas->operaciones == directo.metricas->operaciones);
        COMPROBAR(registro.resultado.metricas->memoriaBytes == directo.metricas->memoriaBytes);
        COMPROBAR(registro.resultado.metricas->estadosProcesados == directo.metricas->estadosProcesados);
        COMPROBAR(registro.resultado.mensaje == directo.mensaje);
    }
    COMPROBAR(contiene(registros[2].resultado.mensaje, "desigualdad triangular"));  // Prim + DFS.

    // Con una lista de algoritmos solo se ejecutan esos, y la referencia se calcula entre ellos.
    const std::vector<RegistroExperimento> aproximados =
        ejecutarExperimento({instancia}, 2, {Algoritmo::PrimDfs, Algoritmo::NearestNeighbor});
    COMPROBAR(aproximados.size() == 2);
    COMPROBAR(aproximados[0].resultado.algoritmo == Algoritmo::PrimDfs);
    COMPROBAR(aproximados[1].resultado.algoritmo == Algoritmo::NearestNeighbor);
    COMPROBAR(aproximados[0].tipoReferencia == "mejorConocida");
    COMPROBAR(aproximados[0].desviacionPct == 0.0 || aproximados[1].desviacionPct == 0.0);

    const std::vector<RegistroExperimento> conExacto =
        ejecutarExperimento({instancia}, 1, {Algoritmo::HeldKarp, Algoritmo::NearestNeighbor});
    COMPROBAR(conExacto[1].tipoReferencia == "optimo");
    COMPROBAR(*conExacto[1].costoReferencia == *conExacto[0].resultado.costoTotal);
    COMPROBAR(*conExacto[1].costoReferencia == *registros[0].resultado.costoTotal);  // El de Backtracking.

    COMPROBAR(ejecutarExperimento({instancia}, 1, {}).empty());
}

}  // namespace

int main() {
    std::filesystem::create_directories(kDirTemporal);
    probarGenerador();
    probarMediana();
    probarCargarCarpeta();
    probarExperimento();
    probarReferenciasEspeciales();
    probarRepeticionesYSeleccion();
    return prueba::terminarPruebas();
}
