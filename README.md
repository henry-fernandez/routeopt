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

**Etapa actual:** preparación de la implementación del Avance 2.

Prioridades iniciales:

1. Carga y validación de instancias.
2. Construcción de grafos y matrices.
3. Implementación de los cuatro algoritmos.
4. Instrumentación de métricas.
5. Pruebas reproducibles y comparación preliminar.

La interfaz web y la integración geográfica se incorporarán progresivamente.

## Compilación y ejecución

El proyecto utilizará CMake y podrá compilarse en Windows mediante un compilador compatible con C++17.

Las instrucciones concretas de compilación, ejecución y pruebas se incorporarán cuando se configure el proyecto.

## Documentación

Consultar `docs/IMPLEMENTACION.md` para conocer las decisiones técnicas, los contratos de datos y los criterios de implementación.