#include "cli/LineaDeComandos.h"

#include <algorithm>
#include <cstddef>
#include <iomanip>
#include <ostream>
#include <sstream>
#include <stdexcept>

#include "algorithms/Algoritmos.h"
#include "core/Modelo.h"
#include "io/JsonInstancia.h"
#include "io/JsonResultado.h"

namespace routeopt {

namespace {

const char* const kUso =
    "Uso:\n"
    "  routeopt resolver <instancia.json> [--algoritmo NOMBRE] [--salida resultados.json]\n"
    "  routeopt ayuda\n"
    "\n"
    "  --algoritmo  backtracking, heldkarp, primdfs, nearest o todos (por defecto: todos)\n"
    "  --salida     guarda los resultados en JSON; sin esta opción solo se muestran en consola\n";

// Argumentos incorrectos: se informan junto con el modo de uso.
class ErrorUso : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// ---------------------------------------------------------------------------------------------
// Lectura de argumentos
// ---------------------------------------------------------------------------------------------

struct OpcionesResolver {
    std::string rutaInstancia;
    std::vector<Algoritmo> algoritmos;
    std::string rutaSalida;  // Vacía: no se guarda JSON.
};

std::vector<Algoritmo> algoritmosDesdeNombre(const std::string& nombre) {
    if (nombre == "backtracking") return {Algoritmo::Backtracking};
    if (nombre == "heldkarp") return {Algoritmo::HeldKarp};
    if (nombre == "primdfs") return {Algoritmo::PrimDfs};
    if (nombre == "nearest") return {Algoritmo::NearestNeighbor};
    if (nombre == "todos") {
        return {Algoritmo::Backtracking, Algoritmo::HeldKarp, Algoritmo::PrimDfs, Algoritmo::NearestNeighbor};
    }
    throw ErrorUso("Algoritmo desconocido '" + nombre +
                   "'. Valores válidos: backtracking, heldkarp, primdfs, nearest, todos");
}

bool esOpcion(const std::string& argumento) {
    return argumento.rfind("--", 0) == 0;
}

// argumentos: lo que sigue a "resolver".
OpcionesResolver leerOpcionesResolver(const std::vector<std::string>& argumentos) {
    OpcionesResolver opciones;
    bool hayAlgoritmo = false;
    bool haySalida = false;

    for (std::size_t i = 0; i < argumentos.size(); ++i) {
        const std::string& argumento = argumentos[i];
        if (argumento == "--algoritmo" || argumento == "--salida") {
            // La opción va seguida de su valor, que no puede faltar, estar vacío ni ser otra opción.
            if (i + 1 >= argumentos.size() || esOpcion(argumentos[i + 1]) || argumentos[i + 1].empty()) {
                throw ErrorUso("Falta el valor de " + argumento);
            }
            ++i;  // Avanzar al valor de la opción.
            const std::string& valor = argumentos[i];

            if (argumento == "--algoritmo") {
                if (hayAlgoritmo) {
                    throw ErrorUso("La opción --algoritmo está repetida");
                }
                hayAlgoritmo = true;
                opciones.algoritmos = algoritmosDesdeNombre(valor);
            } else {
                if (haySalida) {
                    throw ErrorUso("La opción --salida está repetida");
                }
                haySalida = true;
                opciones.rutaSalida = valor;
            }
        } else if (esOpcion(argumento)) {
            throw ErrorUso("Opción desconocida '" + argumento + "'");
        } else if (opciones.rutaInstancia.empty()) {
            opciones.rutaInstancia = argumento;
        } else {
            throw ErrorUso("Argumento de más: '" + argumento + "' (solo se acepta un archivo de instancia)");
        }
    }

    if (opciones.rutaInstancia.empty()) {
        throw ErrorUso("Falta el archivo de la instancia");
    }
    if (!hayAlgoritmo) {
        opciones.algoritmos = algoritmosDesdeNombre("todos");
    }
    return opciones;
}

// ---------------------------------------------------------------------------------------------
// Tabla en consola
// ---------------------------------------------------------------------------------------------

// La primera fila es el encabezado y todas las filas tienen las mismas columnas. Las columnas desde
// `primeraNumerica` se alinean a la derecha. El ancho se mide con size(), que cuenta bytes: sirve
// porque las celdas son texto ASCII (nombres de algoritmos, estados y números, sin tildes).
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
            const std::string relleno(anchos[c] - celda.size(), ' ');
            if (c > 0) {
                salida << "  ";  // Separación entre columnas.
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
    std::ostringstream texto;
    texto << std::fixed << std::setprecision(decimales) << valor;
    return texto.str();
}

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

void imprimirResultados(std::ostream& salida, const Instancia& instancia, const std::vector<Resultado>& resultados) {
    salida << "Instancia: " << instancia.id << " (" << instancia.grafo.numClientes()
           << " clientes, distancias en " << instancia.unidadDistancia << ")\n\n";

    std::vector<std::vector<std::string>> filas{
        {"Algoritmo", "Estado", "Costo", "Tiempo (ms)", "Memoria", "Operaciones", "Estados"}};
    for (const Resultado& r : resultados) {
        std::vector<std::string> fila{aTexto(r.algoritmo), aTexto(r.estado)};
        fila.push_back(r.costoTotal ? conDecimales(*r.costoTotal, 4) : "-");
        if (r.metricas) {
            fila.push_back(conDecimales(r.metricas->tiempoMs, 3));
            fila.push_back(memoriaLegible(r.metricas->memoriaBytes));
            fila.push_back(std::to_string(r.metricas->operaciones));
            fila.push_back(r.metricas->estadosProcesados ? std::to_string(*r.metricas->estadosProcesados) : "-");
        } else {
            fila.insert(fila.end(), {"-", "-", "-", "-"});
        }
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
}

// ---------------------------------------------------------------------------------------------
// Modos
// ---------------------------------------------------------------------------------------------

int modoResolver(const OpcionesResolver& opciones, std::ostream& salida, std::ostream& errores) {
    const Instancia instancia = cargarInstancia(opciones.rutaInstancia);

    std::vector<Resultado> resultados;
    for (const Algoritmo algoritmo : opciones.algoritmos) {
        resultados.push_back(ejecutarAlgoritmo(algoritmo, instancia.grafo));
    }
    imprimirResultados(salida, instancia, resultados);

    if (!opciones.rutaSalida.empty()) {
        guardarResultados(resultados, instancia.id, opciones.rutaSalida);
        salida << "\nResultados guardados en " << opciones.rutaSalida << '\n';
    }

    // NoAplicable y LimiteExcedido son respuestas esperadas; Error indica un fallo real.
    const bool huboError = std::any_of(resultados.begin(), resultados.end(),
                                       [](const Resultado& r) { return r.estado == Estado::Error; });
    if (huboError) {
        errores << "Error: al menos un algoritmo terminó con estado Error (ver mensajes)\n";
        return kSalidaError;
    }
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
        if (modo == "resolver") {
            const std::vector<std::string> resto(argumentos.begin() + 1, argumentos.end());
            return modoResolver(leerOpcionesResolver(resto), salida, errores);
        }
        throw ErrorUso("Modo desconocido '" + modo + "'");
    } catch (const ErrorUso& error) {
        errores << "Error: " << error.what() << "\n\n" << kUso;
        return kSalidaUsoIncorrecto;
    } catch (const std::exception& error) {
        // Archivo ilegible, instancia inválida (con todos sus errores), fallo al guardar, falta de memoria...
        errores << "Error: " << error.what() << '\n';
        return kSalidaError;
    }
}

}  // namespace routeopt
