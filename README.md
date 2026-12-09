# RouteOpt

![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white)
![CMake](https://img.shields.io/badge/CMake-3.21%2B-064F8C?logo=cmake&logoColor=white)
![JavaScript](https://img.shields.io/badge/JavaScript-vanilla-F7DF1E?logo=javascript&logoColor=black)
[![CI](https://github.com/henry-fernandez/routeopt/actions/workflows/ci.yml/badge.svg)](https://github.com/henry-fernandez/routeopt/actions/workflows/ci.yml)
![Licencia MIT](https://img.shields.io/badge/licencia-MIT-blue)

Optimizador de rutas de reparto que resuelve el **Problema del Viajante (TSP)** con cuatro algoritmos implementados desde cero en C++17 y los compara en tiempo, memoria, operaciones y calidad de la ruta. Incluye línea de comandos, una API HTTP local y una interfaz web con Google Maps para armar instancias sobre el mapa y ver la ruta de cada algoritmo.

![Interfaz de RouteOpt: ruta óptima de Held-Karp con 15 clientes sobre el mapa de Lima](docs/img/interfaz.png)

## Qué hace

Un vehículo parte de un almacén, visita a cada cliente una sola vez y regresa, recorriendo la menor distancia posible. RouteOpt:

- **Resuelve con cuatro algoritmos** y muestra la ruta, el costo y las métricas de cada uno:

  | Algoritmo | Tipo | Técnica | Complejidad |
  | --- | --- | --- | --- |
  | Backtracking | Exacto | Búsqueda recursiva con poda por costo parcial | O(n!) |
  | Held-Karp | Exacto | Programación dinámica sobre subconjuntos | O(n² · 2ⁿ) |
  | Prim + DFS | Aproximado (factor 2) | Árbol de expansión mínima + recorrido en preorden | O(n²) |
  | Nearest Neighbor | Heurístico | Elección voraz del cliente más cercano | O(n²) |

- **Recomienda un algoritmo** según el tamaño de la instancia: Backtracking hasta 10 clientes, Held-Karp de 11 a 20 y Nearest Neighbor por encima de 20.
- **Mide cada ejecución:** tiempo (mediana de varias repeticiones), memoria estimada, consultas a la matriz de distancias y estados explorados.
- **Trabaja con coordenadas reales:** calcula distancias geográficas con la fórmula de Haversine y admite matrices asimétricas.
- **Ejecuta experimentos por lotes** sobre carpetas de instancias y los visualiza en gráficas comparativas.

Las librerías externas solo cubren el servidor HTTP, el JSON y las gráficas; toda la optimización está hecha a mano.

## Resultados

Experimento sobre 42 instancias generadas, de 5 a 1000 clientes, con 3 instancias por tamaño y 5 mediciones de tiempo por algoritmo:

![Gráficas comparativas de tiempo, memoria, operaciones y desviación](docs/img/experimentos.png)

| Clientes | Backtracking | Held-Karp | Prim + DFS | Nearest Neighbor |
| ---: | ---: | ---: | ---: | ---: |
| 10 | 8,13 ms | 0,26 ms | 0,002 ms | 0,0004 ms |
| 12 | 144,98 ms | 1,39 ms | 0,003 ms | 0,0007 ms |
| 20 | — | 796,82 ms | 0,004 ms | 0,0008 ms |
| 1000 | — | — | 4,44 ms | 1,57 ms |

*Mediana del tiempo de ejecución. «—»: el algoritmo supera su límite de tamaño (12 clientes para Backtracking y 20 para Held-Karp).*

- **El costo exponencial se ve en los datos:** de 10 a 12 clientes, Backtracking pasa de 8 ms a 145 ms, y Held-Karp tarda casi un segundo con 20.
- **Calidad de los aproximados** frente al óptimo (instancias de hasta 20 clientes): Nearest Neighbor se desvía en promedio un 9,6 % y Prim + DFS un 19,3 %, siempre por debajo de su garantía teórica de 2×.
- **En instancias reales de Lima y Callao** el orden cambia: con 8 y 15 clientes Prim + DFS quedó más cerca del óptimo que Nearest Neighbor.

El análisis completo está en [docs/IMPLEMENTACION.md](docs/IMPLEMENTACION.md#resultados-principales), y los datos crudos, en [`resultados/`](resultados/).

## Arquitectura

```mermaid
flowchart LR
    UI["Interfaz web<br/>HTML · CSS · JavaScript<br/>Google Maps · Chart.js"] -- "JSON sobre HTTP" --> API["Servidor HTTP local<br/>cpp-httplib"]
    CLI["Línea de comandos<br/>resolver · experimento · generar"] --> Motor
    API --> Motor["Motor C++17<br/>4 algoritmos · recomendación · métricas"]
    Motor <--> Datos[("Instancias y resultados<br/>JSON")]
```

Es un monolito modular: el motor no depende de la interfaz ni de Google Maps, que solo se usa para elegir puntos y dibujar rutas.

```
src/
├── core/          Modelo, grafo, validación y tolerancia numérica
├── algorithms/    Los cuatro algoritmos, su ejecución medida y la recomendación
├── io/            Lectura y escritura de instancias y resultados en JSON
├── experiments/   Generador de instancias y experimentos por lotes
├── api/           API HTTP y servidor local
└── cli/           Modos de la línea de comandos
web/               Interfaz web (mapa y página de experimentos)
tests/             12 suites de pruebas con CTest
data/instancias/   Instancias generadas y reales de Lima
```

## Inicio rápido

Requisitos: un compilador de C++17 (probado con g++), CMake 3.21 o superior y Ninja. La guía paso a paso para Windows con MSYS2 está en [docs/GUIA.md](docs/GUIA.md).

```
cmake --preset release
cmake --build --preset release
ctest --preset release
```

Para usar la interfaz web, copia `web/config.ejemplo.js` como `web/config.js`, coloca tu clave de Google Maps y ejecuta:

```
build/routeopt servidor
```

Luego abre `http://127.0.0.1:8080`: haz clic en el mapa para colocar el almacén y los clientes, y pulsa **Resolver**. La página de experimentos (`/experimentos.html`) no necesita clave.

## Línea de comandos

```
build/routeopt resolver data/instancias/ejemplo_n3.json
```

```
Instancia: ejemplo_n3 (3 clientes, distancias en unidades)

Algoritmo        Estado        Costo  Tiempo (ms)  Memoria  Operaciones  Estados
--------------------------------------------------------------------------------
Backtracking     Completado  30.6899       0.0024     40 B           21       16
HeldKarp         Completado  30.6899       0.0022    236 B           18       12
PrimDfs          Completado  30.6899       0.0029    208 B            6        -
NearestNeighbor  Completado  30.6899       0.0005     24 B            6        -

Recomendación:
  Backtracking: Instancia pequeña (hasta 10 clientes): obtiene la ruta óptima en milisegundos con memoria mínima
```

| Modo | Uso |
| --- | --- |
| `resolver <instancia.json>` | Ejecuta los algoritmos (`--algoritmo` elige uno o `recomendado`) y opcionalmente guarda el resultado con `--salida`. |
| `experimento <carpeta>` | Ejecuta los cuatro algoritmos sobre todas las instancias de una carpeta y guarda las métricas. |
| `generar --clientes N --semilla S` | Crea una instancia aleatoria reproducible. |
| `servidor` | Levanta la API y la interfaz web en `127.0.0.1` (`--puerto` para cambiar el 8080). |

`build/routeopt ayuda` muestra todas las opciones.

## Documentación

- [docs/IMPLEMENTACION.md](docs/IMPLEMENTACION.md): formato de las instancias, algoritmos, métricas, API HTTP (`POST /api/ejecuciones`) y decisiones de diseño.
- [docs/GUIA.md](docs/GUIA.md): instalación en Windows, uso detallado de la interfaz y de cada modo, y solución de problemas.

## Contexto

Proyecto final del curso **Análisis y Diseño de Algoritmos** (Ingeniería de Software, 2026), desarrollado por Henry Fernández.

Usa [cpp-httplib](https://github.com/yhirose/cpp-httplib), [nlohmann/json](https://github.com/nlohmann/json) y [Chart.js](https://www.chartjs.org/), incluidas en `external/` y `web/vendor/`, y la fuente [DM Sans](https://fonts.google.com/specimen/DM+Sans) (licencia OFL).
