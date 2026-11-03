# RouteOpt — Especificación de implementación

## 1. Propósito y alcance

RouteOpt resuelve una variante del Problema del Viajante (TSP) para la distribución de pedidos desde un único almacén.

Condiciones del modelo:

- Un almacén y un solo vehículo.
- El almacén corresponde al vértice 0.
- Cada cliente se visita exactamente una vez.
- El recorrido comienza y termina en el almacén.
- La función objetivo minimiza la distancia total.
- No se consideran capacidad vehicular ni ventanas de tiempo.

### Prioridad del Avance 2

Implementar un prototipo algorítmico funcional en C++ que incluya carga y validación de instancias, cuatro algoritmos, métricas y pruebas piloto reproducibles.

La interfaz web, la API HTTP y la integración geográfica corresponden a etapas posteriores.

## 2. Tecnologías y arquitectura

- Lenguaje: C++17.
- Biblioteca estándar: STL.
- Construcción: CMake.
- Pruebas: CTest.
- Control de versiones: Git.
- Entrada y salida estructurada: JSON mediante nlohmann/json.
- Arquitectura: monolito modular.

No se utilizará una base de datos ni un framework complejo para la aplicación.

Los algoritmos serán implementaciones propias y permanecerán independientes de la interfaz y de servicios externos.

## 3. Organización del proyecto

Estructura inicial propuesta:

| Ruta               | Responsabilidad                           |
| ------------------ | ----------------------------------------- |
| `src/core/`        | Modelo de datos, grafo y validaciones     |
| `src/algorithms/`  | Implementaciones de los cuatro algoritmos |
| `src/io/`          | Lectura y escritura de JSON               |
| `src/experiments/` | Mediciones y comparación de resultados    |
| `src/main.cpp`     | Coordinación de la aplicación             |
| `tests/`           | Pruebas reproducibles                     |
| `data/instancias/` | Instancias de referencia                  |
| `external/`        | Dependencias externas mínimas             |
| `frontend/`        | Interfaz web, en una etapa posterior      |

Las estructuras compartidas se definirán en `Modelo.h`. Las funciones de grafos y validación tendrán implementaciones separadas cuando resulte necesario.

No crear archivos o capas adicionales sin una responsabilidad concreta.

## 4. Modelo de datos

### Ubicacion

- `id`: identificador único, `string`.
- `nombre`: nombre descriptivo, `string`.
- `coordenadas`: posición opcional, dos valores `double`.

Las coordenadas podrán ser cartesianas o geográficas. Para estas últimas, `x` representa longitud e `y` latitud.

### Grafo

- `distancias`: matriz `vector<vector<double>>`.

La matriz será la representación principal del grafo y podrá ser simétrica o asimétrica.

### Instancia

- `id`: identificador de la instancia.
- `ubicaciones`: lista de ubicaciones.
- `grafo`: matriz y representación del problema.
- `unidadDistancia`: unidad utilizada.
- `tipoCoordenadas`: cartesianas, geográficas o ninguna.

La posición 0 de las ubicaciones corresponde al almacén.

### Metricas

- `tiempoMs`: tiempo de procesamiento algorítmico.
- `memoriaMB`: medición opcional del pico de memoria.
- `operaciones`: cantidad de operaciones relevantes.
- `estadosProcesados`: contador complementario cuando corresponda.

### Resultado

- `algoritmo`: método ejecutado.
- `estado`: situación de la ejecución.
- `ruta`: secuencia de índices.
- `costoTotal`: distancia total, si existe una ruta válida.
- `metricas`: mediciones de ejecución.
- `mensaje`: explicación de errores o restricciones.

Estados previstos: `Completado`, `NoAplicable`, `LimiteExcedido` y `Error`.

## 5. Contrato de entrada JSON

Campos principales:

| Campo              | Contenido                                |
| ------------------ | ---------------------------------------- |
| `id`               | Identificador de instancia               |
| `unidadDistancia`  | `unidades`, `metros` o `kilometros`      |
| `tipoCoordenadas`  | `cartesianas`, `geograficas` o `ninguna` |
| `ubicaciones`      | Lista ordenada de almacén y clientes     |
| `matrizDistancias` | Matriz numérica, cuando esté disponible  |

Se admitirán dos modalidades:

1. **Matriz importada:** la matriz proporcionada se utiliza directamente; las coordenadas son opcionales.
2. **Coordenadas cartesianas:** si no existe matriz, se calculan distancias euclidianas.

Las coordenadas geográficas sin matriz no generarán automáticamente distancias viales. Para ello se necesitará la integración geográfica posterior.

Cuando existan matriz y coordenadas, prevalecerá la matriz proporcionada.

JSON será el formato estructurado de importación, intercambio y exportación. CSV queda fuera del alcance inicial.

## 6. Validaciones

### Instancias y grafos

- Debe existir un almacén y al menos un cliente.
- Los identificadores deben ser únicos y no vacíos.
- La matriz debe ser cuadrada y corresponder a las ubicaciones.
- Todas las distancias deben ser finitas y no negativas.
- La diagonal principal debe contener ceros.
- La matriz debe proporcionar las conexiones necesarias para construir recorridos completos.

No se exigirá simetría para el modelo general.

### Rutas

Para `n` clientes, una ruta válida tendrá `n + 2` elementos.

- Debe comenzar y terminar en 0.
- Debe incluir todos los clientes exactamente una vez.
- No debe contener índices inexistentes.
- Su costo se calculará con una función compartida.

Las comparaciones numéricas utilizarán una tolerancia definida y probada durante la implementación.

## 7. Contratos algorítmicos

Los cuatro algoritmos recibirán un grafo validado mediante una referencia constante y devolverán un resultado compatible.

No utilizarán clases base, herencia ni patrones de diseño innecesarios.

| Algoritmo        | Técnica                                | Complejidad temporal |
| ---------------- | -------------------------------------- | -------------------- |
| Backtracking     | Exploración recursiva con poda simple  | O(n · n!)            |
| Held-Karp        | Programación dinámica con subconjuntos | O(n² · 2ⁿ)           |
| Prim + DFS       | MST y recorrido en profundidad         | O(n²)                |
| Nearest Neighbor | Selección voraz del vecino más cercano | O(n²)                |

Backtracking y Held-Karp deberán obtener soluciones óptimas cuando completen su ejecución.

Prim + DFS se aplicará inicialmente a matrices simétricas. Su garantía de aproximación de factor 2 solo se reconocerá cuando también se cumpla la desigualdad triangular.

Nearest Neighbor comenzará siempre en el almacén.

Los empates se resolverán determinísticamente, priorizando índices menores cuando corresponda.

Los límites preventivos de ejecución y memoria se definirán a partir de pruebas piloto.

## 8. Instrumentación y comparación

- Tiempo: `std::chrono::steady_clock`.
- Memoria: pico del proceso en Windows, procurando ejecuciones aisladas.
- Operaciones: evaluaciones relevantes de distancias, contabilizadas consistentemente.
- Estados procesados: contador complementario específico del algoritmo.
- Costo: función común aplicada a la ruta.
- Desviación: comparación respecto al óptimo demostrado o a la mejor solución registrada.

No se incluirán lectura de archivos, consultas externas ni visualización dentro de la medición del tiempo algorítmico.

Cuando una métrica no esté disponible, se representará como ausente, no mediante un valor inventado.

El cálculo de desviación identificará explícitamente el tipo de referencia utilizada. No se calculará un porcentaje si la distancia de referencia es cero.

## 9. Pruebas y experimentos

Se utilizará CTest para verificar comportamientos mediante pruebas C++ reproducibles.

Comprobaciones iniciales:

- Validación de matrices y datos incorrectos.
- Cálculo del costo de rutas conocidas.
- Inicio y retorno al almacén.
- Visita única a cada cliente.
- Coincidencia del costo óptimo de Backtracking y Held-Karp.
- Comportamiento de Prim + DFS según las propiedades de la matriz.
- Funcionamiento de Nearest Neighbor y desempates.

Para las pruebas piloto se emplearán instancias simuladas con semillas controladas.

Tamaños iniciales propuestos: 5, 7 y 9 clientes; posteriormente 12 y 14 cuando sean viables.

La cantidad de instancias, repeticiones y límites de recursos podrá ajustarse según las primeras mediciones.

Las comparaciones oficiales utilizarán compilación Release y un entorno documentado.

## 10. Interfaz y API HTTP — Etapa posterior

La aplicación final tendrá un frontend HTML, CSS y JavaScript comunicado con un servidor HTTP local desarrollado en C++.

Se utilizará una API HTTP/JSON pequeña con convenciones REST:

- `POST /api/ejecuciones`: ejecutar uno o varios algoritmos.
- `GET /api/health`: verificación opcional del servidor.
- Solicitudes independientes, sin sesiones obligatorias.
- Respuestas JSON consistentes.
- Métodos HTTP y códigos de estado apropiados.

El servidor servirá también los archivos del frontend, evitando un segundo servidor y configuraciones CORS innecesarias.

La biblioteca HTTP definitiva se seleccionará durante esa etapa. cpp-httplib es el candidato inicial.

El servidor escuchará localmente en `127.0.0.1`.

## 11. Integración geográfica — Etapa posterior

Google Maps Platform se contempla para seleccionar ubicaciones, obtener distancias viales y visualizar rutas.

La optimización del orden de visitas será realizada exclusivamente por los algoritmos C++.

El sistema deberá funcionar con instancias simuladas sin depender de Internet.

La integración geográfica se abordará después de estabilizar el motor y la interfaz, considerando costos y restricciones de las APIs.

## 12. Criterios para iniciar y cerrar etapas

La implementación comenzará por las estructuras, la construcción del grafo y las validaciones.

Cada módulo deberá compilar, tener responsabilidades claras y contar con pruebas relevantes antes de considerarse completado.

Para el Avance 2 deberán existir evidencias reproducibles de:

1. Carga de instancias.
2. Construcción y validación de grafos.
3. Backtracking y Held-Karp.
4. Prim + DFS y Nearest Neighbor.
5. Métricas y cálculo de costos.
6. Simulaciones piloto y resultados preliminares.

Las decisiones pendientes se resolverán cuando resulten necesarias y se actualizará este documento únicamente si afectan al diseño o los contratos establecidos.