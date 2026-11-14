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

Los cuatro algoritmos están implementados directamente en C++, sin bibliotecas ni servicios externos de optimización.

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

**Etapa actual:** Avance 2 completo (prototipo funcional, pruebas reproducibles y simulaciones piloto).

| Componente | Estado |
| --- | --- |
| Modelo de datos, grafo y validaciones | Implementado y probado |
| Carga y exportación JSON de instancias y resultados | Implementado y probado |
| Backtracking y Held-Karp | Implementado y probado |
| Prim + DFS y Nearest Neighbor | Implementado y probado |
| Ejecutable `routeopt`: modos `resolver`, `experimento` y `generar` | Implementado y probado |
| Simulaciones piloto y resultados preliminares | 24 instancias en `data/instancias/piloto/`; resultados en `resultados/piloto.json` |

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

Para un solo algoritmo se agrega `--algoritmo backtracking`, `heldkarp`, `primdfs` o `nearest`.

Generar una instancia aleatoria reproducible (la misma semilla produce siempre el mismo archivo). En este ejemplo se guarda dentro de `build/`, que Git ignora:

```
build\routeopt generar --clientes 10 --semilla 4 --salida build\prueba_n10.json
```

Repetir la corrida piloto (los cuatro algoritmos sobre las 24 instancias, 5 repeticiones):

```
build\routeopt experimento data\instancias\piloto --salida resultados\piloto.json
```

`build\routeopt ayuda` muestra el modo de uso. Los detalles (opciones, salida en consola, formato JSON y códigos de salida) están en `docs/IMPLEMENTACION.md`, secciones 9 y 10.

## Documentación

Consultar `docs/IMPLEMENTACION.md` para conocer las decisiones técnicas, los contratos de datos y los criterios de implementación.