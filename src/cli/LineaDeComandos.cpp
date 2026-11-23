#include "cli/LineaDeComandos.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <iomanip>
#include <map>
#include <ostream>
#include <set>
#include <sstream>
#include <stdexcept>

#include "algorithms/Algoritmos.h"
#include "algorithms/Recomendacion.h"
#include "api/Servidor.h"
#include "core/Modelo.h"
#include "experiments/Experimento.h"
#include "experiments/Generador.h"
#include "io/JsonInstancia.h"
#include "io/JsonResultado.h"

namespace routeopt {

namespace {

const char* const kUso =
    "Uso:\n"
    "  routeopt resolver <instancia.json> [--algoritmo NOMBRE] [--salida resultados.json]\n"
    "  routeopt experimento <carpeta> [--repeticiones N] [--salida resultados.json]\n"
    "  routeopt generar --clientes N --semilla S --salida instancia.json\n"
    "  routeopt servidor [--puerto N] [--web carpeta]\n"
    "  routeopt ayuda\n"
    "\n"
    "  --algoritmo     backtracking, heldkarp, primdfs, nearest, recomendado o todos (por defecto: todos)\n"
    "  --repeticiones  mediciones de tiempo por algoritmo; se informa la mediana (por defecto: 5)\n"
    "  --salida        archivo JSON donde se guardan los resultados o la instancia generada\n"
    "  --puerto        puerto local del servidor HTTP (por defecto: 8080)\n"
    "  --web           carpeta con los archivos de la interfaz web (por defecto: web)\n";

constexpr std::uint64_t kRepeticionesPorDefecto = 5;

// Error de argumentos: se informa junto con el modo de uso y devuelve el código 2. Es un tipo propio
// para distinguirlo de los demás errores en el catch. using: hereda los constructores de runtime_error.
class ErrorUso : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// Lectura de argumentos: separar posicionales y opciones, y convertir sus valores.

// Argumentos de un modo: los posicionales (un archivo o una carpeta) y las opciones "--nombre valor".
struct ArgumentosModo {
    std::vector<std::string> posicionales;
    std::map<std::string, std::string> opciones;
};

bool esOpcion(const std::string& argumento) {
    return argumento.rfind("--", 0) == 0;  // ¿Empieza con "--"? (C++17 no tiene starts_with).
}

// Separa posicionales y opciones. Rechaza las opciones que el modo no admite, las repetidas y las
// que no tienen valor.
ArgumentosModo separarArgumentos(const std::vector<std::string>& argumentos, const std::set<std::string>& permitidas) {
    ArgumentosModo resultado;
    for (std::size_t i = 0; i < argumentos.size(); ++i) {
        const std::string& argumento = argumentos[i];
        if (!esOpcion(argumento)) {
            resultado.posicionales.push_back(argumento);
            continue;
        }
        if (permitidas.count(argumento) == 0) {
            throw ErrorUso("Opción desconocida '" + argumento + "'");
        }
        if (resultado.opciones.count(argumento) > 0) {
            throw ErrorUso("La opción " + argumento + " está repetida");
        }
        // La opción va seguida de su valor, que no puede faltar, estar vacío ni ser otra opción.
        if (i + 1 >= argumentos.size() || argumentos[i + 1].empty() || esOpcion(argumentos[i + 1])) {
            throw ErrorUso("Falta el valor de " + argumento);
        }
        ++i;
        resultado.opciones[argumento] = argumentos[i];
    }
    return resultado;
}

// El único argumento posicional del modo (el archivo de la instancia o la carpeta).
std::string unicoPosicional(const ArgumentosModo& argumentos, const std::string& queFalta) {
    if (argumentos.posicionales.empty()) {
        throw ErrorUso("Falta " + queFalta);
    }
    if (argumentos.posicionales.size() > 1) {
        throw ErrorUso("Argumento de más: '" + argumentos.posicionales[1] + "'");
    }
    return argumentos.posicionales[0];
}

// Valor de una opción, o `porDefecto` si no se indicó.
std::string valorOpcion(const ArgumentosModo& argumentos, const std::string& nombre, const std::string& porDefecto) {
    if (argumentos.opciones.count(nombre) == 0) {
        return porDefecto;
    }
    return argumentos.opciones.at(nombre);
}

std::string opcionObligatoria(const ArgumentosModo& argumentos, const std::string& nombre) {
    if (argumentos.opciones.count(nombre) == 0) {
        throw ErrorUso("Falta la opción " + nombre);
    }
    return argumentos.opciones.at(nombre);
}

// Convierte el valor de una opción en un entero mayor o igual que `minimo`. Solo acepta dígitos:
// rechaza signos, decimales y espacios.
std::uint64_t leerEntero(const std::string& texto, const std::string& opcion, std::uint64_t minimo) {
    bool soloDigitos = !texto.empty();
    for (const char c : texto) {
        if (c < '0' || c > '9') {
            soloDigitos = false;
        }
    }
    if (!soloDigitos) {
        throw ErrorUso("El valor de " + opcion + " debe ser un número entero: '" + texto + "'");
    }

    std::uint64_t valor = 0;
    try {
        // stoull: texto a entero de 64 bits; out_of_range si no cabe.
        valor = std::stoull(texto);
    } catch (const std::out_of_range&) {
        throw ErrorUso("El valor de " + opcion + " es demasiado grande: '" + texto + "'");
    }
    if (valor < minimo) {
        throw ErrorUso("El valor de " + opcion + " debe ser al menos " + std::to_string(minimo));
    }
    return valor;
}

// Valores de --algoritmo que no son un algoritmo concreto.
const char* const kAlgoritmoTodos = "todos";
const char* const kAlgoritmoRecomendado = "recomendado";

// Se comprueba antes de cargar la instancia, para informar primero los errores de argumentos.
void comprobarNombreAlgoritmo(const std::string& nombre) {
    if (nombre == kAlgoritmoTodos || nombre == kAlgoritmoRecomendado || algoritmoDesdeNombre(nombre)) {
        return;
    }
    throw ErrorUso("Algoritmo desconocido '" + nombre +
                   "'. Valores válidos: backtracking, heldkarp, primdfs, nearest, recomendado, todos");
}

// Algoritmos que pide --algoritmo. "recomendado" depende del tamaño de la instancia ya cargada.
std::vector<Algoritmo> algoritmosSolicitados(const std::string& nombre, const Recomendacion& recomendacion) {
    if (nombre == kAlgoritmoTodos) {
        return kTodosLosAlgoritmos;
    }
    if (nombre == kAlgoritmoRecomendado) {
        return {recomendacion.algoritmo};
    }
    return {*algoritmoDesdeNombre(nombre)};  // El nombre ya fue comprobado.
}

// Tablas en consola.

// La primera fila es el encabezado y todas las filas tienen las mismas columnas. Las columnas desde
// `primeraNumerica` se alinean a la derecha. El ancho se mide con size(), que cuenta bytes: sirve
// porque las celdas son texto ASCII (ids generados, nombres de algoritmos, estados y números). Un id
// con tildes solo desalinearía su fila un espacio.
void imprimirTabla(std::ostream& salida, const std::vector<std::vector<std::string>>& filas,
                   std::size_t primeraNumerica) {
    // Ancho de cada columna: el de su celda más larga.
    std::vector<std::size_t> anchos(filas[0].size(), 0);
    for (const std::vector<std::string>& fila : filas) {
        for (std::size_t c = 0; c < fila.size(); ++c) {
            anchos[c] = std::max(anchos[c], fila[c].size());
        }
    }

    for (std::size_t f = 0; f < filas.size(); ++f) {
        for (std::size_t c = 0; c < filas[f].size(); ++c) {
            const std::string& celda = filas[f][c];
            const std::string relleno(anchos[c] - celda.size(), ' ');  // Texto de n espacios.
            if (c > 0) {
                salida << "  ";
            }
            if (c >= primeraNumerica) {
                salida << relleno << celda;  // Números: alineados a la derecha.
            } else {
                salida << celda << relleno;
            }
        }
        salida << '\n';
        if (f == 0) {  // Línea bajo el encabezado.
            std::size_t total = 0;
            for (const std::size_t ancho : anchos) {
                total += ancho;
            }
            salida << std::string(total + 2 * (anchos.size() - 1), '-') << '\n';
        }
    }
}

std::string conDecimales(double valor, int decimales) {
    // fixed + setprecision: siempre la misma cantidad de decimales (30.6899, no 30.69 ni 3.07e+01).
    std::ostringstream texto;
    texto << std::fixed << std::setprecision(decimales) << valor;
    return texto.str();
}

// En KB y MB de 1024 bytes.
std::string memoriaLegible(std::size_t bytes) {
    if (bytes < 1024) {
        return std::to_string(bytes) + " B";
    }
    const double kb = static_cast<double>(bytes) / 1024.0;
    if (kb < 1024.0) {
        return conDecimales(kb, 1) + " KB";
    }
    return conDecimales(kb / 1024.0, 1) + " MB";
}

// Encabezados y celdas comunes a las tablas de resolver y experimento. El tiempo lleva 4 decimales,
// la resolución del reloj (0.0001 ms). "-" indica un dato que no existe.
const std::vector<std::string> kEncabezadosResultado{"Estado", "Costo", "Tiempo (ms)", "Memoria", "Operaciones",
                                                     "Estados"};

std::vector<std::string> celdasResultado(const Resultado& r) {
    std::vector<std::string> celdas{aTexto(r.estado)};
    celdas.push_back(r.costoTotal ? conDecimales(*r.costoTotal, 4) : "-");
    if (r.metricas) {
        celdas.push_back(conDecimales(r.metricas->tiempoMs, 4));
        celdas.push_back(memoriaLegible(r.metricas->memoriaBytes));
        celdas.push_back(std::to_string(r.metricas->operaciones));
        celdas.push_back(r.metricas->estadosProcesados ? std::to_string(*r.metricas->estadosProcesados) : "-");
    } else {
        celdas.insert(celdas.end(), {"-", "-", "-", "-"});  // Tiempo, memoria, operaciones y estados.
    }
    return celdas;
}

// La ruta con los id de las ubicaciones, por ejemplo: ALM -> C2 -> C3 -> C1 -> ALM.
std::string rutaConIds(const std::vector<int>& ruta, const Instancia& instancia) {
    std::string texto;
    for (std::size_t k = 0; k < ruta.size(); ++k) {
        if (k > 0) {
            texto += " -> ";
        }
        const auto posicion = static_cast<std::size_t>(ruta[k]);
        texto += instancia.ubicaciones.at(posicion).id;
    }
    return texto;
}

void imprimirResultados(std::ostream& salida, const Instancia& instancia, const std::vector<Resultado>& resultados,
                        const Recomendacion& recomendacion) {
    salida << "Instancia: " << instancia.id << " (" << instancia.grafo.numClientes()
           << " clientes, distancias en " << instancia.unidadDistancia << ")\n\n";

    std::vector<std::string> encabezado{"Algoritmo"};
    // Agrega las columnas comunes al final del encabezado.
    encabezado.insert(encabezado.end(), kEncabezadosResultado.begin(), kEncabezadosResultado.end());
    std::vector<std::vector<std::string>> filas{encabezado};
    for (const Resultado& r : resultados) {
        std::vector<std::string> fila{aTexto(r.algoritmo)};
        const std::vector<std::string> celdas = celdasResultado(r);
        fila.insert(fila.end(), celdas.begin(), celdas.end());
        filas.push_back(fila);
    }
    imprimirTabla(salida, filas, 2);

    // Cada título se imprime solo si hay al menos una ruta (o un mensaje) que mostrar.
    bool tituloRutasImpreso = false;
    for (const Resultado& r : resultados) {
        if (r.ruta.empty()) {
            continue;
        }
        if (!tituloRutasImpreso) {
            salida << "\nRutas:\n";
            tituloRutasImpreso = true;
        }
        salida << "  " << aTexto(r.algoritmo) << ": " << rutaConIds(r.ruta, instancia) << '\n';
    }

    bool tituloMensajesImpreso = false;
    for (const Resultado& r : resultados) {
        if (r.mensaje.empty()) {
            continue;
        }
        if (!tituloMensajesImpreso) {
            salida << "\nMensajes:\n";
            tituloMensajesImpreso = true;
        }
        salida << "  " << aTexto(r.algoritmo) << ": " << r.mensaje << '\n';
    }

    salida << "\nRecomendación:\n  " << aTexto(recomendacion.algoritmo) << ": " << recomendacion.motivo << '\n';
}

void imprimirExperimento(std::ostream& salida, const std::vector<RegistroExperimento>& registros) {
    std::vector<std::string> encabezado{"Instancia", "Algoritmo"};
    encabezado.insert(encabezado.end(), kEncabezadosResultado.begin(), kEncabezadosResultado.end());
    encabezado.push_back("Desv. %");
    std::vector<std::vector<std::string>> filas{encabezado};
    for (const RegistroExperimento& registro : registros) {
        std::vector<std::string> fila{registro.instancia, aTexto(registro.resultado.algoritmo)};
        const std::vector<std::string> celdas = celdasResultado(registro.resultado);
        fila.insert(fila.end(), celdas.begin(), celdas.end());
        fila.push_back(registro.desviacionPct ? conDecimales(*registro.desviacionPct, 2) : "-");
        filas.push_back(fila);
    }
    imprimirTabla(salida, filas, 3);

    salida << "\nTiempo: mediana de las repeticiones.\n"
           << "Desv. %: diferencia con el óptimo (Backtracking o Held-Karp) o, si ninguno terminó, con la\n"
           << "mejor ruta encontrada. Los detalles y mensajes de cada ejecución están en el JSON.\n";

    // Los errores sí se muestran: indican un fallo real.
    for (const RegistroExperimento& registro : registros) {
        if (registro.resultado.estado == Estado::Error) {
            salida << "\nError en " << registro.instancia << " con " << aTexto(registro.resultado.algoritmo) << ": "
                   << registro.resultado.mensaje << '\n';
        }
    }
}

// Los modos del programa.

int modoResolver(const ArgumentosModo& argumentos, std::ostream& salida, std::ostream& errores) {
    const std::string rutaInstancia = unicoPosicional(argumentos, "el archivo de la instancia");
    const std::string nombreAlgoritmo = valorOpcion(argumentos, "--algoritmo", kAlgoritmoTodos);
    comprobarNombreAlgoritmo(nombreAlgoritmo);
    const std::string rutaSalida = valorOpcion(argumentos, "--salida", "");

    const Instancia instancia = cargarInstancia(rutaInstancia);
    const Recomendacion recomendacion = recomendarAlgoritmo(instancia.grafo.numClientes());
    std::vector<Resultado> resultados;
    for (const Algoritmo algoritmo : algoritmosSolicitados(nombreAlgoritmo, recomendacion)) {
        resultados.push_back(ejecutarAlgoritmo(algoritmo, instancia.grafo));
    }
    imprimirResultados(salida, instancia, resultados, recomendacion);

    if (!rutaSalida.empty()) {
        guardarResultados(resultados, instancia.id, rutaSalida);
        salida << "\nResultados guardados en " << rutaSalida << '\n';
    }

    // NoAplicable y LimiteExcedido son respuestas esperadas; Error indica un fallo real.
    bool huboError = false;
    for (const Resultado& r : resultados) {
        if (r.estado == Estado::Error) {
            huboError = true;
        }
    }
    if (huboError) {
        errores << "Error: al menos un algoritmo terminó con estado Error (ver mensajes)\n";
        return kSalidaError;
    }
    return kSalidaExito;
}

int modoExperimento(const ArgumentosModo& argumentos, std::ostream& salida, std::ostream& errores) {
    const std::string carpeta = unicoPosicional(argumentos, "la carpeta de instancias");
    const std::string textoRepeticiones = valorOpcion(argumentos, "--repeticiones", std::to_string(kRepeticionesPorDefecto));
    const auto repeticiones = static_cast<std::size_t>(leerEntero(textoRepeticiones, "--repeticiones", 1));
    const std::string rutaSalida = valorOpcion(argumentos, "--salida", "");

    const std::vector<Instancia> instancias = cargarInstanciasDeCarpeta(carpeta);
    salida << "Experimento: " << instancias.size() << " instancias de " << carpeta << ", " << repeticiones
           << " repeticiones por algoritmo\n\n";
    const std::vector<RegistroExperimento> registros = ejecutarExperimento(instancias, repeticiones);
    imprimirExperimento(salida, registros);

    if (!rutaSalida.empty()) {
        guardarExperimento(registros, rutaSalida);
        salida << "\nResultados guardados en " << rutaSalida << '\n';
    }

    bool huboError = false;
    for (const RegistroExperimento& registro : registros) {
        if (registro.resultado.estado == Estado::Error) {
            huboError = true;
        }
    }
    if (huboError) {
        errores << "Error: al menos una ejecución terminó con estado Error\n";
        return kSalidaError;
    }
    return kSalidaExito;
}

int modoGenerar(const ArgumentosModo& argumentos, std::ostream& salida) {
    if (!argumentos.posicionales.empty()) {
        throw ErrorUso("Argumento de más: '" + argumentos.posicionales[0] + "'");
    }
    const auto clientes = static_cast<std::size_t>(leerEntero(opcionObligatoria(argumentos, "--clientes"), "--clientes", 1));
    const std::uint64_t semilla = leerEntero(opcionObligatoria(argumentos, "--semilla"), "--semilla", 0);
    const std::string rutaSalida = opcionObligatoria(argumentos, "--salida");

    // El id de la instancia es el nombre del archivo sin extensión: final_n0005_s1.json -> final_n0005_s1.
    const std::string id = std::filesystem::path(rutaSalida).stem().string();
    if (id.empty()) {
        throw ErrorUso("--salida debe terminar en un nombre de archivo");
    }

    const Instancia instancia = generarInstancia(clientes, semilla, id);
    guardarInstancia(instancia, rutaSalida, false);  // Sin matriz: se recalcula a partir de las coordenadas.
    salida << "Instancia " << id << " generada (" << clientes << " clientes, semilla " << semilla << ") en "
           << rutaSalida << '\n';
    return kSalidaExito;
}

int modoServidor(const ArgumentosModo& argumentos, std::ostream& salida) {
    if (!argumentos.posicionales.empty()) {
        throw ErrorUso("Argumento de más: '" + argumentos.posicionales[0] + "'");
    }
    const std::string textoPuerto = valorOpcion(argumentos, "--puerto", std::to_string(kPuertoPorDefecto));
    const std::uint64_t puerto = leerEntero(textoPuerto, "--puerto", 1);
    if (puerto > static_cast<std::uint64_t>(kPuertoMaximo)) {
        throw ErrorUso("El valor de --puerto debe ser como máximo " + std::to_string(kPuertoMaximo));
    }
    const std::string carpetaWeb = valorOpcion(argumentos, "--web", kCarpetaWebPorDefecto);

    // No vuelve hasta que el servidor se detiene con Ctrl+C.
    iniciarServidor(carpetaWeb, static_cast<int>(puerto), salida);
    return kSalidaExito;
}

}  // namespace

int ejecutarLineaDeComandos(const std::vector<std::string>& argumentos, std::ostream& salida,
                            std::ostream& errores) {
    try {
        if (argumentos.empty()) {
            throw ErrorUso("Falta el modo de ejecución");
        }
        const std::string& modo = argumentos.front();
        if (modo == "ayuda" || modo == "--ayuda" || modo == "--help" || modo == "-h") {
            salida << kUso;
            return kSalidaExito;
        }

        // Los argumentos sin el nombre del modo.
        const std::vector<std::string> resto(argumentos.begin() + 1, argumentos.end());
        if (modo == "resolver") {
            return modoResolver(separarArgumentos(resto, {"--algoritmo", "--salida"}), salida, errores);
        }
        if (modo == "experimento") {
            return modoExperimento(separarArgumentos(resto, {"--repeticiones", "--salida"}), salida, errores);
        }
        if (modo == "generar") {
            return modoGenerar(separarArgumentos(resto, {"--clientes", "--semilla", "--salida"}), salida);
        }
        if (modo == "servidor") {
            return modoServidor(separarArgumentos(resto, {"--puerto", "--web"}), salida);
        }
        throw ErrorUso("Modo desconocido '" + modo + "'");
    } catch (const ErrorUso& error) {
        // El orden de los catch importa: ErrorUso también es un runtime_error, así que este catch debe
        // ir antes que el general o nunca se usaría.
        errores << "Error: " << error.what() << "\n\n" << kUso;
        return kSalidaUsoIncorrecto;
    } catch (const std::exception& error) {
        // Archivo ilegible, instancia inválida (con todos sus errores), fallo al guardar, puerto ocupado,
        // falta de memoria...
        errores << "Error: " << error.what() << '\n';
        return kSalidaError;
    }
}

}  // namespace routeopt
