# RouteOpt

Sistema de optimización de rutas de distribución desarrollado para el curso de Análisis y Diseño de Algoritmos.

## Descripción

RouteOpt es una aplicación para calcular y comparar rutas de distribución mediante diferentes estrategias algorítmicas.

El problema se modela como una variante del Problema del Viajante (TSP): un vehículo parte de un almacén, visita cada cliente exactamente una vez y regresa al punto de origen, buscando minimizar la distancia total.

## Algoritmos

- **Backtracking:** solución exacta mediante exploración sistemática.
- **Held-Karp:** solución exacta mediante programación dinámica.
- **Prim + DFS:** aproximación basada en un árbol de expansión mínima.
- **Nearest Neighbor:** heurística voraz del vecino más cercano.

Los cuatro algoritmos se implementarán directamente en C++.

## Tecnologías

- **Lenguaje:** C++17.
- **Compilación:** CMake y compilador compatible con C++17.
- **Pruebas:** CTest.
- **Datos:** JSON.
- **Frontend previsto:** HTML, CSS y JavaScript.
- **Backend previsto:** servidor HTTP local en C++.

## Arquitectura

Monolito modular que separa la representación de datos, los algoritmos, la experimentación y la interfaz de usuario.

El motor algorítmico es independiente de la interfaz web y de los servicios geográficos externos.

## Estado del desarrollo

**Etapa actual:** implementación del Avance 2.

| Componente | Estado |
| --- | --- |
| Modelo de datos, grafo y validaciones | Implementado y probado |
| Carga y exportación JSON de instancias y resultados | Implementado y probado |
| Backtracking y Held-Karp | Implementado y probado |
| Prim + DFS y Nearest Neighbor | Implementado y probado |
| Ejecutable `routeopt`: modo `resolver` | Implementado y probado |
| Ejecutable `routeopt`: modos `experimento` y `generar` | Pendiente |
| Simulaciones piloto y resultados preliminares | Pendiente |

La interfaz web y la integración geográfica se incorporarán en una versión posterior.

## Compilación y pruebas

Requisitos (entorno de referencia):

- MSYS2 con el entorno UCRT64: `g++`, `cmake` (3.21 o superior) y `ninja`.
- La carpeta `C:\msys64\ucrt64\bin` en el `PATH`.

Desde la raíz del proyecto:

```
cmake --preset release
cmake --build --preset release
ctest --preset release
```

Todo lo generado queda en `build/`. En Visual Studio Code, la extensión CMake Tools detecta el preset **Release (MSYS2 UCRT64 + Ninja)** y permite compilar y ejecutar las pruebas desde la barra inferior.

## Ejecución

Resolver una instancia con los cuatro algoritmos y guardar los resultados en JSON:

```
build\routeopt resolver data\instancias\ejemplo_n3.json --salida resultados\ejemplo_n3.json
```

Para un solo algoritmo se agrega `--algoritmo backtracking`, `heldkarp`, `primdfs` o `nearest`. `build\routeopt ayuda` muestra el modo de uso. Los detalles (salida en consola, códigos de salida) están en `docs/IMPLEMENTACION.md`, sección 9.

## Documentación

Consultar `docs/IMPLEMENTACION.md` para conocer las decisiones técnicas, los contratos de datos y los criterios de implementación.