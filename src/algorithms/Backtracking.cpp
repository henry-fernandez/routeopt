// Backtracking con poda por costo parcial.
//
// Idea: construir la ruta cliente por cliente desde el almacén. En cada paso se prueba cada cliente
// no visitado, en orden creciente de índice. Si el costo acumulado ya iguala o supera la mejor ruta
// completa encontrada, esa rama no puede mejorarla (las distancias son >= 0) y se abandona.
//
// Desempate: la mejor ruta solo se reemplaza ante una mejora estricta del costo calculado, así que
// entre rutas de igual costo se conserva la primera encontrada (la de índices menores primero). Con
// distancias decimales, dos rutas de igual costo pueden diferir en el último decimal por redondeo
// (una ruta y su inversa suman los mismos tramos en otro orden); entonces gana la de menor costo
// calculado, aunque no sea la primera.

#include <limits>

#include "algorithms/Algoritmos.h"

namespace routeopt {

namespace {

// Estado que comparten todas las llamadas recursivas. Agruparlo en un struct evita pasar estos
// datos como parámetros en cada llamada.
struct Busqueda {
    const std::vector<std::vector<double>>& d;  // Referencia a la matriz: no se copia.
    std::size_t n;  // Número de clientes.

    // 1 si el vértice ya está en la ruta actual. Se usa char y no bool porque vector<bool> es un
    // caso especial que guarda bits; con char cada marca ocupa 1 byte, como cuenta la memoria.
    std::vector<char> visitado;
    std::vector<int> rutaActual;  // Empieza en 0; crece y decrece durante la búsqueda.
    std::vector<int> mejorRuta;
    double mejorCosto = std::numeric_limits<double>::infinity();

    std::uint64_t operaciones = 0;
    std::uint64_t nodosExplorados = 0;

    // Estado inicial: solo el almacén está visitado y la ruta actual es [0].
    Busqueda(const std::vector<std::vector<double>>& distancias, std::size_t clientes)
        : d(distancias), n(clientes), visitado(clientes + 1, 0) {
        visitado[0] = 1;
        rutaActual.reserve(n + 1);
        rutaActual.push_back(0);
    }

    // Prueba todas las formas de continuar la ruta desde `actual`, que ya acumula `costoParcial`.
    void explorar(std::size_t actual, double costoParcial) {
        ++nodosExplorados;

        if (rutaActual.size() == n + 1) {  // Todos los clientes visitados: cerrar el ciclo.
            ++operaciones;
            const double costoTotal = costoParcial + d[actual][0];
            if (costoTotal < mejorCosto) {
                mejorCosto = costoTotal;
                mejorRuta = rutaActual;
                mejorRuta.push_back(0);
            }
            return;
        }

        for (std::size_t j = 1; j <= n; ++j) {
            if (visitado[j]) {
                continue;
            }
            ++operaciones;
            const double nuevoCosto = costoParcial + d[actual][j];
            if (nuevoCosto >= mejorCosto) {
                continue;  // Poda: esta rama ya no puede mejorar la mejor ruta conocida.
            }
            visitado[j] = 1;
            rutaActual.push_back(static_cast<int>(j));  // La ruta usa int (formato JSON).
            explorar(j, nuevoCosto);
            // Retroceso: deshacer la elección para probar el siguiente cliente.
            rutaActual.pop_back();
            visitado[j] = 0;
        }
    }
};

}  // namespace

SolucionAlgoritmo resolverBacktracking(const Grafo& grafo) {
    const std::size_t n = grafo.numClientes();

    Busqueda busqueda(grafo.distancias, n);
    busqueda.explorar(0, 0.0);

    SolucionAlgoritmo solucion;
    solucion.ruta = busqueda.mejorRuta;
    solucion.operaciones = busqueda.operaciones;
    solucion.estadosProcesados = busqueda.nodosExplorados;
    // Marcas de visitados + ruta actual + mejor ruta. No incluye la pila de llamadas recursivas
    // (profundidad n), cuyo tamaño por llamada depende del compilador.
    solucion.memoriaBytes = (n + 1) * sizeof(char) + (n + 1) * sizeof(int) + (n + 2) * sizeof(int);
    return solucion;
}

}  // namespace routeopt
