# Especificación de implementación de RouteOpt

## 1. Propósito y alcance

RouteOpt resuelve una variante del Problema del Viajante (TSP) para la distribución de pedidos desde un único almacén:

- un almacén, que es el vértice 0, y un solo vehículo;
- cada cliente se visita exactamente una vez;
- el recorrido comienza y termina en el almacén;
- la función objetivo minimiza la distancia total;
- no se consideran capacidad vehicular ni ventanas de tiempo.

Notación: `n` es el número de clientes. El grafo tiene `V = n + 1` vértices.

El Avance 2 fue un prototipo algorítmico en C++: carga y validación de instancias, los cuatro algoritmos, métricas y pruebas piloto reproducibles. La etapa final agregó la interfaz web, la API HTTP y la integración geográfica (secciones 11 y 12), y reutiliza los formatos de entrada y salida descritos aquí. La sección 13 indica dónde se cumple cada criterio de las dos etapas.

## 2. Tecnologías y arquitectura

- C++17 con la biblioteca estándar (STL), CMake, CTest y Git.
- Monolito modular, sin bases de datos ni frameworks. Los algoritmos son implementaciones propias, independientes de la interfaz y de servicios externos.

| Dependencia | Versión | Dónde está | Uso |
| ----------- | ------- | ---------- | --- |
| nlohmann/json | 3.12.0 | `external/nlohmann/json.hpp` | Lectura y escritura de JSON |
| cpp-httplib | 0.64.0 | `external/httplib/httplib.h` | Servidor HTTP local; solo en `src/api/Servidor.cpp` y su prueba, `tests/test_servidor.cpp` |
| Chart.js | 4.5.1 | `web/vendor/chart.umd.min.js` | Gráficas de la página de experimentos (sección 11) |
| Maps JavaScript API | — | La carga el navegador desde Google | Mapa de la página de rutas (sección 12) |

Las tres primeras tienen licencia MIT y están copiadas en el repositorio como un único archivo cada una, sin gestor de paquetes ni paso de compilación. Por eso el proyecto compila y la página de experimentos funciona sin acceso a Internet.

El proyecto de cpp-httplib no prueba oficialmente MinGW; aquí se verificó que compila sin avisos y funciona con el enlace estático del entorno de referencia. Su cabecera es grande y agrega unos 20 s a la compilación de cada uno de los dos archivos que la usan.

### Entorno de referencia

- Compilador: g++ de MSYS2 UCRT64, con generador Ninja.
- Configuración compartida en `CMakePresets.json`: un único preset `release` que compila en `build/`.
- Con MinGW el enlace es estático (`-static`): el ejecutable no depende de las DLL de MSYS2 y funciona en computadoras sin el compilador instalado.

## 3. Organización del proyecto

| Ruta               | Responsabilidad                           |
| ------------------ | ----------------------------------------- |
| `src/core/`        | Modelo de datos, grafo y validaciones     |
| `src/algorithms/`  | Los cuatro algoritmos, su ejecución común y la recomendación |
| `src/io/`          | Lectura y escritura de JSON               |
| `src/experiments/` | Generación de instancias y mediciones     |
| `src/api/`         | API HTTP (`Api`) y servidor local sobre cpp-httplib (`Servidor`) |
| `src/cli/`         | Línea de comandos: argumentos, tablas y códigos de salida |
| `src/main.cpp`     | Punto de entrada: solo llama a `src/cli/` |
| `web/`             | Archivos de la interfaz web que entrega el servidor; `web/vendor/` contiene Chart.js |
| `tests/`           | Pruebas reproducibles                     |
| `data/instancias/` | Instancias de referencia; en subcarpetas, las del piloto (`piloto/`), las del experimento final (`final/`) y las de coordenadas geográficas reales (`reales/`) |
| `resultados/`      | Resultados de los experimentos            |
| `external/`        | Cabeceras de nlohmann/json y cpp-httplib  |

Las estructuras compartidas están en `src/core/Modelo.h`; la del registro de experimento (`RegistroExperimento`), en `src/experiments/Experimento.h`.

## 4. Modelo de datos

| Estructura | Campos |
| ---------- | ------ |
| `Ubicacion` | `id`, identificador único, y `nombre`, descriptivo: ambos `string` y obligatorios. `coordenadas`: posición `{x, y}` en `double`, opcional según `tipoCoordenadas`; en coordenadas geográficas, `x` es la longitud e `y` la latitud. |
| `Grafo` | `distancias`: matriz `vector<vector<double>>` de `V × V`. Es la representación principal del grafo: completa, simétrica o asimétrica. |
| `Instancia` | `id`, `ubicaciones` (el almacén en la posición 0), `grafo`, `unidadDistancia`, `tipoCoordenadas` (cartesianas, geográficas o ninguna) y `semilla`, opcional: la semilla con la que se generó. |
| `Metricas` | `tiempoMs`, `memoriaBytes`, `operaciones` y `estadosProcesados`, este último ausente cuando no corresponde (sección 8). |
| `Resultado` | `algoritmo`; `estado`; `ruta`, secuencia de posiciones de ubicaciones; `costoTotal`, si existe una ruta válida; `metricas`; y `mensaje`, que explica errores, restricciones o garantías. |

Estados: `Completado`, `NoAplicable`, `LimiteExcedido` y `Error`.

## 5. Formato de entrada JSON

| Campo              | Contenido                                           |
| ------------------ | --------------------------------------------------- |
| `id`               | Identificador de instancia                          |
| `unidadDistancia`  | `unidades`, `metros` o `kilometros`                 |
| `tipoCoordenadas`  | `cartesianas`, `geograficas` o `ninguna`            |
| `ubicaciones`      | Lista ordenada: almacén en la posición 0, clientes  |
| `matrizDistancias` | Matriz numérica `V × V`, cuando esté disponible     |
| `semilla`          | Opcional; semilla usada si la instancia fue generada |

Ejemplo (`data/instancias/ejemplo_n3.json`). No tiene matriz: las distancias se calculan con las coordenadas. Las instancias generadas incluyen además `semilla` (ver `data/instancias/piloto/`).

```json
{
  "id": "ejemplo_n3",
  "unidadDistancia": "unidades",
  "tipoCoordenadas": "cartesianas",
  "ubicaciones": [
    { "id": "ALM", "nombre": "Almacén central", "coordenadas": { "x": 0.0, "y": 0.0 } },
    { "id": "C1", "nombre": "Bodega Norte", "coordenadas": { "x": 2.0, "y": 7.5 } },
    { "id": "C2", "nombre": "Tienda Sur", "coordenadas": { "x": -3.0, "y": -4.0 } },
    { "id": "C3", "nombre": "Mercado Este", "coordenadas": { "x": 6.0, "y": 1.0 } }
  ]
}
```

Las distancias se obtienen de una de tres formas:

1. **Matriz importada:** si existe matriz, se usa directamente; prevalece sobre las coordenadas.
2. **Coordenadas cartesianas sin matriz:** distancias euclidianas en `double`, sin redondeo.
3. **Coordenadas geográficas sin matriz:** distancias en línea recta sobre la superficie terrestre, con la fórmula de haversine sobre una esfera de radio 6 371 008,8 m (radio medio de la Tierra). En las coordenadas, `x` es la longitud e `y` la latitud, en grados decimales. El resultado se expresa en la unidad de la instancia, que debe ser `metros` o `kilometros`: con `unidades` la instancia se rechaza. Ejemplo: `data/instancias/reales/ejemplo_lima_n5.json`.

La distancia geográfica no es el recorrido por calles: es simétrica y cumple la desigualdad triangular, así que Prim + DFS se aplica con su garantía. Las distancias viales, si se necesitan, se cargan como matriz importada.

Reglas de coherencia:

- Si `tipoCoordenadas` es `cartesianas` o `geograficas`, todas las ubicaciones deben tener `coordenadas`.
- Si `tipoCoordenadas` es `ninguna`, la matriz es obligatoria; las coordenadas presentes se conservan, pero no se usan.

Reglas de lectura y escritura:

- Los campos desconocidos se rechazan, para detectar erratas como `matrizDistancia`.
- Si una clave aparece repetida en el mismo objeto, prevalece la última, como hace nlohmann/json.
- Una instancia inválida se rechaza informando todos los errores encontrados, no solo el primero.
- Al guardar, solo pueden omitir la matriz las instancias cuyas distancias se recalculan al cargarlas: con coordenadas cartesianas, o geográficas en metros o kilómetros.
- Las instancias y los resultados se leen y se guardan solo en JSON.

## 6. Validaciones

### Instancias y grafos

- Debe existir un almacén y al menos un cliente.
- Los identificadores deben ser únicos y no vacíos; los nombres, no vacíos. Un texto formado solo por espacios cuenta como vacío.
- La matriz debe ser cuadrada y de tamaño `V × V`.
- La matriz debe ser completa: todas las distancias finitas y no negativas. No se admiten aristas faltantes.
- La diagonal principal debe contener ceros.
- Las coordenadas geográficas deben tener la latitud (`y`) en [−90, 90] y la longitud (`x`) en [−180, 180].

Una matriz completa con distancias finitas garantiza la conectividad que pide la guía (RF05): entre cualquier par de ubicaciones existe un camino directo.

No se exige simetría para el modelo general. Dijkstra como preprocesamiento de grafos incompletos queda fuera del alcance.

### Rutas

Para `n` clientes, una ruta válida tiene `n + 2` elementos.

- Debe comenzar y terminar en 0.
- Debe incluir todos los clientes exactamente una vez.
- No debe contener índices inexistentes.
- Su costo se calcula con una única función compartida, `calcularCostoRuta`.

### Tolerancia numérica

Dos valores `a` y `b` se consideran iguales si:

```
|a − b| ≤ 1e-9 · max(1, |a|, |b|)
```

Se aplica a la comparación de costos y a las comprobaciones de simetría y desigualdad triangular.

## 7. Algoritmos

Cada algoritmo es una función independiente, declarada en `src/algorithms/Algoritmos.h`. Recibe un grafo validado mediante una referencia constante y devuelve su ruta con sus contadores. El envoltorio común `ejecutarAlgoritmo` convierte esa salida en un `Resultado`: es el único punto que valida el grafo, aplica los límites, valida la ruta y calcula su costo. El tiempo se mide con un cronómetro que comparte con `medirTiempoMs`, la función que repite solo la medición en los experimentos (sección 8).

| Algoritmo        | Técnica                                         | Tiempo     | Espacio adicional |
| ---------------- | ----------------------------------------------- | ---------- | ----------------- |
| Backtracking     | Exploración recursiva con poda por costo parcial | O(n!)      | O(n)              |
| Held-Karp        | Programación dinámica con subconjuntos          | O(n² · 2ⁿ) | O(n · 2ⁿ)         |
| Prim + DFS       | MST y recorrido en profundidad (preorden)       | O(n²)      | O(n)              |
| Nearest Neighbor | Selección voraz del vecino más cercano          | O(n²)      | O(n)              |

Backtracking y Held-Karp obtienen soluciones óptimas cuando completan su ejecución.

**Backtracking:** con el almacén fijo, explora órdenes de clientes. Una rama se abandona cuando su costo parcial es mayor o igual que el mejor costo completo encontrado.

**Held-Karp:** los estados son pares (subconjunto de clientes visitados, último cliente). Reconstruye la ruta a partir de la tabla de predecesores.

**Prim + DFS:** solo se aplica a matrices simétricas; con una matriz asimétrica devuelve `NoAplicable`. Con una matriz simétrica se ejecuta siempre, y `mensaje` indica si se cumple la desigualdad triangular, condición para la garantía de aproximación de factor 2. Ambas comprobaciones se hacen antes de medir el tiempo, porque son propiedades de la instancia y no parte del algoritmo. La triangular es O(V³) y, en instancias grandes, tarda mucho más que el propio algoritmo (sección 10). Prim usa la versión con arreglos, O(V²), adecuada para grafos completos; el DFS en preorden visita los hijos en orden creciente.

**Nearest Neighbor:** comienza siempre en el almacén y avanza al cliente no visitado más cercano. Funciona con matrices asimétricas, usando la distancia en el sentido del viaje.

Prim + DFS y Nearest Neighbor consultan la matriz exactamente `n(n + 1) / 2` veces y no tienen límite de tamaño.

### Desempates

Los empates se resuelven determinísticamente, priorizando índices menores en cada decisión del algoritmo:

- **Backtracking** prueba los clientes en orden creciente y solo reemplaza la mejor ruta si el costo calculado es estrictamente menor. Ante un empate exacto devuelve la primera ruta óptima en ese orden (por ejemplo, `0 1 2 3 0` cuando todas las distancias son iguales). Con distancias decimales, una ruta y su inversa en una matriz simétrica suman los mismos tramos en otro orden y pueden diferir en el último decimal por redondeo; entonces se queda la de menor costo calculado, que no siempre es la primera. Por ejemplo, en `final_n0005_s1` devuelve `0 5 3 1 4 2 0` y no su inversa `0 2 4 1 3 5 0`.
- **Held-Karp** elige el menor índice al guardar predecesores y al cerrar el ciclo, pero reconstruye la ruta desde el final hacia atrás: entre rutas óptimas puede devolver otra distinta, a menudo la inversa (por ejemplo, `0 3 2 1 0`).

Ambos devuelven siempre la misma ruta para la misma instancia. La coincidencia entre algoritmos exactos se verifica sobre el costo óptimo, no sobre la ruta.

### Límites de ejecución

| Algoritmo    | Máximo de clientes |
| ------------ | ------------------ |
| Backtracking | 12                 |
| Held-Karp    | 20                 |

Si `n` supera el límite, el algoritmo no se ejecuta y devuelve `LimiteExcedido`. Las mediciones piloto confirmaron estos límites en el entorno de referencia: Backtracking con 12 clientes tardó entre 80 y 320 ms, y Held-Karp con 18, unos 140 ms y 40 MB.

### Recomendación de algoritmo

`recomendarAlgoritmo` (`src/algorithms/Recomendacion.h`) sugiere un algoritmo según el número de clientes (RF11):

| Tramo (`categoria`) | Clientes | Algoritmo | Motivo |
| ------------------- | -------- | --------- | ------ |
| `pequena` | 1 a 10 | Backtracking | Ruta óptima en milisegundos con memoria mínima. |
| `mediana` | 11 a 20 | Held-Karp | Ruta óptima mucho más rápido que Backtracking, a cambio de más memoria. |
| `grande` | Más de 20 | Nearest Neighbor | Los exactos no son viables. Prim + DFS es la alternativa con garantía de factor 2 si la matriz es simétrica y cumple la desigualdad triangular. |

La recomendación depende solo del tamaño: no ejecuta ningún algoritmo ni revisa la matriz. El experimento final (sección 10) respalda los umbrales:

- **10 clientes:** Backtracking tarda unos 8 ms y usa 103 bytes. Con 12 ya tarda unos 145 ms, contra 1,4 ms de Held-Karp.
- **20 clientes:** Held-Karp tarda unos 0,8 s y usa 180 MB; es su límite de ejecución.
- **Más de 20:** en las 15 instancias simuladas grandes, Nearest Neighbor obtuvo una ruta más corta que Prim + DFS.

Held-Karp fue más rápido que Backtracking en todos los tamaños; Backtracking se recomienda en instancias pequeñas por su memoria mínima y porque su tiempo es despreciable. En las instancias reales de Lima, Nearest Neighbor no siempre supera a Prim + DFS (sección 10): la regla para instancias grandes es una preferencia general, no una garantía.

Los umbrales de 10 y 20 clientes están repetidos en `web/js/agregacion.js`, que marca los tramos en la página de experimentos: si cambian aquí, hay que cambiarlos también ahí.

## 8. Instrumentación y comparación

- **Tiempo:** `std::chrono::steady_clock`, solo del algoritmo: no incluye lectura de archivos, consultas externas ni visualización. En el entorno de referencia mide en pasos de 0.0001 ms, así que los tiempos por debajo de unos 0.01 ms (Prim + DFS y Nearest Neighbor en instancias pequeñas) son poco precisos; para esos casos conviene comparar las operaciones. Los tiempos varían entre corridas y equipos; las demás métricas son deterministas.
- **Repeticiones:** en un experimento, la primera ejecución de cada algoritmo pasa por `ejecutarAlgoritmo`, con todas sus comprobaciones. Las siguientes solo repiten la medición con `medirTiempoMs`, sin volver a validar el grafo ni a comprobar la simetría y la desigualdad triangular, que no cambian entre repeticiones. Con esto la corrida final bajó de 52 s a 26 s en el entorno de referencia, con los mismos resultados.
- **Memoria:** estimación en bytes de las estructuras principales de cada algoritmo (tablas, rutas, marcas de visitados, árbol). Se excluye la matriz de entrada, común a todos. En Backtracking y en el DFS de Prim no se incluye la pila de llamadas recursivas, cuyo tamaño por llamada depende del compilador. Held-Karp usa una tabla de costos (`double`) y una de predecesores (1 byte) de `2ⁿ · n` posiciones: unos 40 MB con 18 clientes y 180 MB con 20.
- **Operaciones:** cada consulta a la matriz de distancias realizada por el algoritmo, contada igual en los cuatro. Se excluye el cálculo final del costo con la función compartida.
- **Estados procesados:** nodos explorados en Backtracking; estados (subconjunto, último cliente) calculados en Held-Karp; ausente en Prim + DFS y Nearest Neighbor.
- **Desviación:** diferencia porcentual con el óptimo demostrado o con la mejor solución registrada, indicando cuál de las dos referencias se usó. Se calcula en el modo `experimento` y en la API, que reutiliza ese cálculo; no en `resolver` (sección 9).

## 9. Salida y ejecución

### Formato de salida JSON

Cada resultado contiene los campos de `Resultado` y el identificador de la instancia. La ruta usa posiciones de la lista de ubicaciones. Los campos y las métricas que no corresponden valen `null`.

Ejemplo de Held-Karp con la instancia de la sección 5 (costo redondeado; el tiempo varía entre corridas):

```json
{
  "instancia": "ejemplo_n3",
  "algoritmo": "HeldKarp",
  "estado": "Completado",
  "ruta": [0, 2, 3, 1, 0],
  "costoTotal": 30.6899,
  "metricas": {
    "tiempoMs": 0.0011,
    "memoriaBytes": 236,
    "operaciones": 18,
    "estadosProcesados": 12
  },
  "mensaje": null
}
```

Backtracking devuelve la ruta inversa, `0 1 3 2 0`; en una matriz simétrica ambas cuestan lo mismo (sección 7, desempates).

Con `NoAplicable`, `LimiteExcedido` o `Error`, `ruta` y `costoTotal` valen `null` y `mensaje` explica el motivo. `metricas` vale `null` cuando el algoritmo no llegó a ejecutarse (`NoAplicable` o `LimiteExcedido`). Con `Error` después de ejecutarse, por ejemplo por una ruta inválida, las métricas medidas se conservan.

### Modos de ejecución

Un único ejecutable `routeopt` con cuatro modos:

```
routeopt resolver <instancia.json> [--algoritmo NOMBRE] [--salida resultados.json]
routeopt experimento <carpeta> [--repeticiones N] [--salida resultados.json]
routeopt generar --clientes N --semilla S --salida instancia.json
routeopt servidor [--puerto N] [--web carpeta]
routeopt ayuda
```

Reglas comunes: cada opción se indica una sola vez, y se rechazan las opciones que el modo no admite y los argumentos de más. `--salida` crea las carpetas que falten. Los valores numéricos son enteros sin signo.

#### Modo `resolver`

Carga una instancia y ejecuta uno o todos los algoritmos.

- `--algoritmo`: `backtracking`, `heldkarp`, `primdfs`, `nearest`, `recomendado` o `todos` (por defecto), en minúsculas. `recomendado` ejecuta solo el algoritmo sugerido para el tamaño de la instancia (sección 7).
- `--salida`: guarda la lista de resultados en JSON con el formato anterior. Sin esta opción solo se muestra la consola. La recomendación no se guarda en este archivo.

En consola se muestran:

1. una tabla con estado, costo, tiempo, memoria, operaciones y estados procesados de cada algoritmo (`-` cuando el dato no existe);
2. las rutas, con los `id` de las ubicaciones;
3. los mensajes (garantía de Prim + DFS o motivo de `NoAplicable`, `LimiteExcedido` y `Error`);
4. la recomendación de algoritmo para la instancia, con su motivo. Se muestra siempre, aunque se haya pedido otro algoritmo.

#### Modo `experimento`

Carga todos los archivos `.json` de la carpeta (sin entrar en subcarpetas), ordenados por nombre de archivo, y ejecuta los cuatro algoritmos sobre cada instancia. Si un archivo no se puede cargar, o si dos archivos tienen el mismo `id`, el experimento se detiene indicando cuáles. Por eso los resultados deben guardarse fuera de esa carpeta: un archivo de resultados no es una instancia e impediría la siguiente corrida.

- `--repeticiones`: mediciones de tiempo por algoritmo, al menos 1 (por defecto, 5). Se informa la mediana. Los algoritmos que no se ejecutan (`NoAplicable`, `LimiteExcedido`) no se repiten.
- `--salida`: guarda los registros en JSON.

Referencia de calidad de cada instancia:

- `optimo`: el costo de Backtracking o Held-Karp, si alguno terminó. Si ambos terminan con costos distintos, el experimento se detiene con un error, porque indicaría un fallo en un algoritmo exacto.
- `mejorConocida`: si ningún exacto terminó, el menor costo encontrado.

La desviación es `(costo − referencia) / referencia · 100`. No se calcula sin costo, sin referencia o con referencia 0.

Cada registro del JSON tiene los campos del resultado individual y, a continuación, los del experimento. Ejemplo tomado de `resultados/piloto.json` (números redondeados):

```json
{
  "instancia": "piloto_n05_s1",
  "algoritmo": "NearestNeighbor",
  "estado": "Completado",
  "ruta": [0, 5, 3, 4, 1, 2, 0],
  "costoTotal": 2839.0758,
  "metricas": { "tiempoMs": 0.0003, "memoriaBytes": 34, "operaciones": 15, "estadosProcesados": null },
  "mensaje": null,
  "clientes": 5,
  "repeticiones": 5,
  "tipoReferencia": "optimo",
  "costoReferencia": 2779.0071,
  "desviacionPct": 2.1615
}
```

`metricas.tiempoMs` es la mediana; `repeticiones` vale 0 si el algoritmo no se ejecutó; `tipoReferencia`, `costoReferencia` y `desviacionPct` valen `null` cuando no corresponden. En consola se muestra una tabla con una fila por instancia y algoritmo, y los mensajes de los resultados con estado `Error`.

#### Modo `generar`

Crea una instancia cartesiana con `--clientes` clientes (al menos 1) y la guarda sin matriz, porque se recalcula a partir de las coordenadas al cargarla:

- coordenadas enteras en [0, 1000], obtenidas con `std::mt19937_64(semilla)` como el resto de dividir entre 1001. Ese generador produce la misma secuencia en cualquier compilador (`uniform_int_distribution` no lo garantiza);
- ids `ALM`, `C1`, `C2`…; nombres `Almacén central`, `Cliente 1`…; unidad `unidades`;
- el `id` de la instancia es el nombre del archivo sin extensión (`piloto_n05_s1.json` → `piloto_n05_s1`), y la semilla queda registrada.

La misma semilla produce siempre el mismo archivo.

#### Modo `servidor`

Inicia el servidor HTTP local de la sección 11 y sigue en ejecución hasta que se interrumpe con Ctrl+C.

- `--puerto`: puerto donde escucha, entre 1 y 65535 (por defecto, 8080).
- `--web`: carpeta con los archivos de la interfaz (por defecto, `web`, relativa a la carpeta desde donde se ejecuta).

En consola muestra la dirección donde escucha y una línea por cada llamada a la API, con el método, la ruta y el código de respuesta. Si la carpeta no existe o el puerto no se puede abrir, por ejemplo porque está ocupado, termina con el código 1 sin quedarse escuchando.

#### Códigos de salida (todos los modos)

| Código | Significado |
| ------ | ----------- |
| 0 | Ejecución correcta. `NoAplicable` y `LimiteExcedido` son respuestas esperadas, no errores. |
| 1 | Archivo o carpeta ilegible, JSON mal formado, instancia inválida (se listan todos sus errores), fallo al guardar, algún algoritmo con estado `Error`, exactos que no coinciden o, en el modo `servidor`, carpeta de la interfaz inexistente o puerto que no se puede abrir. |
| 2 | Argumentos incorrectos; se muestra además el modo de uso. |

En Windows la consola se cambia a UTF-8 mientras se ejecuta el programa, para mostrar bien las tildes, y se restaura al terminar.

## 10. Pruebas y experimentos

### Pruebas

Las pruebas son ejecutables propios, sin frameworks externos, registrados en CTest. Las comprobaciones usan las macros de `tests/Comprobar.h`: cada fallo indica archivo y línea, y la prueba termina con código distinto de 0. Los archivos temporales que generan quedan dentro de `build/`.

| Prueba | Qué comprueba |
| ------ | ------------- |
| `test_numerico` | Tolerancia numérica, textos del modelo y disponibilidad de nlohmann/json. |
| `test_validacion` | Matrices euclidiana y geográfica, simetría, desigualdad triangular, validación de grafos, instancias y rutas, y función de costo. |
| `test_json` | Formato de entrada (modalidades, coherencia, errores), ida y vuelta de instancias y formato de salida. |
| `test_exactos` | Backtracking y Held-Karp contra una fuerza bruta (hasta 8 clientes) y entre sí (hasta 10 clientes con matrices simétricas y asimétricas, y 12 con simétricas); límites, métricas, empates y determinismo. |
| `test_aproximados` | Prim + DFS (aplicabilidad, garantía de factor 2, mensaje sin garantía) y Nearest Neighbor (matrices asimétricas, desempates); operaciones `n(n + 1) / 2`. |
| `test_recomendacion` | Tramos de la recomendación (bordes en 10 y 20 clientes) y conversión de nombres de algoritmo. |
| `test_experimentos` | Generador (reproducibilidad y valores fijos de la semilla 1), carga de carpetas, mediana, referencias, desviaciones, repeticiones, selección de algoritmos y JSON del experimento. |
| `test_cli` | Los modos de la línea de comandos: salida en consola, archivos JSON, errores de uso y de archivo, y códigos de salida. Del modo `servidor`, solo los errores previos a abrir el puerto. |
| `test_api` | Lógica de la API sin abrir un puerto: ejecución completa, selección de algoritmos, estados esperados, instancia geográfica y errores de la solicitud. |
| `test_servidor` | El servidor real en un puerto libre de `127.0.0.1`, consultado con el cliente de cpp-httplib: rutas, códigos, tipos de contenido, archivos de la interfaz, carpeta inexistente y puerto ocupado. |
| `routeopt_resolver`, `routeopt_sin_argumentos` | El ejecutable real: termina bien con `ejemplo_n3.json` y falla sin argumentos. |

La interfaz web no tiene pruebas automáticas: se verifica a mano en el navegador contra el servidor en ejecución. El servidor y la API que usa sí están cubiertos por `test_servidor` y `test_api`.

### Experimentos

El experimento piloto (Avance 2) y el final, que agrega instancias grandes y datos reales, siguen el mismo método:

- Las instancias simuladas se generan una vez con `routeopt generar` y una semilla controlada, y se guardan como JSON junto con su semilla. Los experimentos leen esos archivos, de modo que los resultados no dependen del compilador.
- Se generan 3 instancias por tamaño (semillas 1, 2 y 3).
- Cada algoritmo se ejecuta 5 veces por instancia y se reporta la mediana del tiempo; las demás métricas son deterministas. Al repetir una corrida solo cambian los tiempos.
- El experimento ejecuta los cuatro algoritmos en todas las instancias y los límites de la sección 7 deciden cuáles corren: por encima de su límite, un algoritmo queda registrado como `LimiteExcedido`.
- Las comparaciones oficiales usan compilación Release en el entorno de referencia (sección 2).

| Conjunto | Instancias | Clientes | Resultados |
| -------- | ---------- | -------- | ---------- |
| Piloto | 24 en `data/instancias/piloto/` | 5 a 18 | `resultados/piloto.json` (96 registros) |
| Final | 42 en `data/instancias/final/` | 5 a 1000 | `resultados/final.json` (168 registros) |
| Reales | 4 en `data/instancias/reales/` | 5, 8, 15 y 30 | `resultados/reales.json` (16 registros) |

Tamaños de las instancias simuladas:

| Grupo    | Clientes                 | Algoritmos que se ejecutan |
| -------- | ------------------------ | -------------------------- |
| Pequeñas | 5, 7, 9 y 10             | Los cuatro |
| Medianas | 12, 14, 16, 18 y 20 (el piloto llega hasta 18) | Held-Karp, Prim + DFS y Nearest Neighbor; Backtracking solo con 12, su límite |
| Grandes  | 50, 100, 200, 500 y 1000 (solo en el final) | Prim + DFS y Nearest Neighbor |

Las instancias se generaron con estos comandos (PowerShell, desde la raíz del proyecto), que las vuelven a producir idénticas. El número de clientes lleva dos dígitos en el piloto (`n05`) y cuatro en el final (`n0005`), para que el orden por nombre de archivo coincida con el orden por tamaño.

```powershell
foreach ($n in 5, 7, 9, 10, 12, 14, 16, 18) { foreach ($s in 1, 2, 3) {
    .\build\routeopt generar --clientes $n --semilla $s --salida ("data\instancias\piloto\piloto_n{0:D2}_s{1}.json" -f $n, $s) } }

foreach ($n in 5, 7, 9, 10, 12, 14, 16, 18, 20, 50, 100, 200, 500, 1000) { foreach ($s in 1, 2, 3) {
    .\build\routeopt generar --clientes $n --semilla $s --salida ("data\instancias\final\final_n{0:D4}_s{1}.json" -f $n, $s) } }
```

Las instancias reales tienen un centro de distribución en Santa Anita y clientes en distritos de Lima y Callao, con las coordenadas aproximadas del centro de cada distrito y distancias en línea recta (sección 5). `lima_n08`, `lima_n15` y `lima_n30` son anidadas: cada una contiene los clientes de la anterior. `ejemplo_lima_n5` es la instancia de ejemplo de la sección 5.

Corridas (compilación Release):

```
.\build\routeopt experimento data\instancias\piloto --salida resultados\piloto.json
.\build\routeopt experimento data\instancias\final --salida resultados\final.json
.\build\routeopt experimento data\instancias\reales --salida resultados\reales.json
```

La corrida de `data/instancias/final/` tarda unos 26 s, sobre todo en Held-Karp con 20 clientes y en la comprobación de la desigualdad triangular con 1000.

### Resultados principales

Desviación de los aproximados en `resultados/final.json`:

| Grupo | Prim + DFS | Nearest Neighbor |
| ----- | ---------- | ---------------- |
| Pequeñas | 18,1 % sobre el óptimo en promedio (máximo 34,3 %) | 2,8 % en promedio (máximo 13,3 %) |
| Medianas | 20,3 % en promedio (máximo 32,9 %) | 15,0 % en promedio (máximo 27,3 %) |
| Grandes | Entre 11,1 % y 25,9 % más larga que la de Nearest Neighbor | La mejor ruta encontrada en las 15 instancias |

- En las instancias grandes no hay óptimo conocido: la referencia es la mejor ruta encontrada (`mejorConocida`), así que la desviación solo compara los dos algoritmos entre sí.
- Con 1000 clientes, Prim + DFS tarda unos 4,4 ms y Nearest Neighbor unos 1,6 ms. La comprobación de la desigualdad triangular, que no forma parte del algoritmo, tarda unos 2 s.
- En `resultados/reales.json` el orden entre los dos aproximados cambia: con 8 y 15 clientes Prim + DFS quedó más cerca del óptimo (29,2 % y 12,4 %) que Nearest Neighbor (33,0 % y 33,5 %), y con 30 clientes Nearest Neighbor fue mejor por 0,6 %.

Las gráficas comparativas y la tabla resumen de estos archivos se ven en la página "Experimentos" de la interfaz web (sección 11), que también los exporta como imágenes PNG y CSV.

## 11. Interfaz y API HTTP (etapa final)

Una interfaz web se comunica con un servidor HTTP local en C++, que se inicia con `routeopt servidor` (sección 9). El servidor:

- escucha solo en `127.0.0.1`: no acepta conexiones de otras computadoras;
- entrega los archivos de la carpeta de la interfaz desde la raíz (`/` es `index.html`);
- atiende la API bajo `/api/`. Cada solicitud es independiente; no hay sesiones.

La lógica de la API está en `src/api/Api.*` y no depende de la biblioteca HTTP; `src/api/Servidor.*` es la capa que la conecta con cpp-httplib. El motor algorítmico no depende de ninguna de las dos.

### Interfaz web

Está escrita en HTML, CSS y JavaScript con módulos ES, sin frameworks ni paso de compilación: el navegador carga los archivos tal como están en `web/`. Tiene dos páginas, enlazadas desde la cabecera:

- **"Rutas"** (`index.html`): un mapa de Google para elegir las ubicaciones, los controles para resolver y la comparación de los algoritmos.
- **"Experimentos"** (`experimentos.html`): las gráficas comparativas y la tabla resumen de un archivo de resultados del modo `experimento`.

| Archivo | Responsabilidad |
| ------- | --------------- |
| `css/estilos.css` | Estilos de las dos páginas |
| `index.html` | Estructura de la página "Rutas" |
| `js/app.js` | Estado de la página "Rutas" (ubicaciones y resultados), controles y coordinación de los demás módulos |
| `js/mapa.js` | Carga de Google Maps, marcadores y dibujo de la ruta |
| `js/instancia.js` | Nombres de las ubicaciones y conversión desde y hacia el formato de la sección 5 |
| `js/api.js` | Llamada a `POST /api/ejecuciones` y sus errores |
| `js/resultados.js` | Nombres de los algoritmos, formato de los números, y resumen, recomendación, tabla y ruta de la página "Rutas" |
| `experimentos.html` | Estructura de la página "Experimentos" |
| `js/experimentos.js` | Estado de la página "Experimentos", métricas que se muestran y tabla resumen |
| `js/agregacion.js` | Lectura del archivo de resultados, medianas por tamaño y algoritmo, y texto del CSV |
| `js/graficas.js` | Gráficas de líneas con Chart.js |
| `js/descargas.js` | Descarga de los archivos que generan las dos páginas |
| `vendor/chart.umd.min.js` | Chart.js 4.5.1 (sección 2) |
| `fonts/dm-sans-latin-wght-normal.woff2` | Tipografía DM Sans, local y con peso variable (de `@fontsource-variable/dm-sans` 5.3.0); respaldo `system-ui` |
| `fonts/OFL.txt` | Licencia de DM Sans (SIL Open Font License 1.1) |
| `config.ejemplo.js` | Plantilla de la configuración local (sección 12) |

Página "Rutas":

- **Ubicaciones:** cada clic en el mapa agrega una. La primera es el almacén (`ALM`) y las siguientes son los clientes (`C1`, `C2`…). El `id` depende de la posición en la lista: al eliminar una ubicación, las siguientes se renumeran. El nombre se puede editar y los marcadores se pueden arrastrar.
- **Clientes al azar:** agrega la cantidad indicada dentro de la zona visible del mapa, para armar instancias medianas y grandes. Los puntos no distinguen tierra de agua.
- **Resolver:** envía la instancia sin matriz, con `tipoCoordenadas` = `geograficas` y `unidadDistancia` = `metros`, junto con los algoritmos marcados.
- **Resultados:** primero, la distancia de la ruta dibujada y cuánto más larga es que la referencia; después, la recomendación con su motivo, la tabla comparativa y los mensajes de cada algoritmo. La tabla agrupa las columnas en "Resultado" (costo en km y desviación) y "Rendimiento" (tiempo, memoria, operaciones y estados). Al elegir una fila se dibuja esa ruta; por defecto se muestra la del algoritmo recomendado si completó y, si no, la de menor costo.
- **Etiquetas de calidad:** "Óptimo" marca una ruta de Backtracking o Held-Karp que completó, o una aproximada cuyo costo iguala el óptimo que demostró un exacto (tolerancia de la sección 6); sin un exacto, ninguna ruta lo lleva. "hasta 2×" marca a Prim + DFS solo cuando el servidor confirma en su mensaje que se cumple la desigualdad triangular. Como la API no tiene un campo para la garantía, la página reconoce el comienzo de ese mensaje; si el texto cambia, la etiqueta deja de mostrarse.
- **Distribución:** en escritorio, la cabecera y el panel de controles quedan fijos, y el mapa llena el resto de la pantalla salvo una franja inferior. En esa franja se ven, sin desplazarse, la distancia de la ruta y la recomendación; la tabla y lo demás siguen debajo. Antes de resolver, la franja dice qué va a aparecer en ella. Si el panel no entra en la pantalla, primero se achica la lista de ubicaciones, y "Resolver" queda fijo al pie del panel. En pantallas angostas hay una sola columna con el mapa primero y, al resolver, la página baja hasta los resultados.
- **Ruta:** segmentos rectos entre paradas consecutivas, con una flecha que indica el sentido. Cada marcador muestra además su lugar en el orden de visita.
- **Archivos:** "Guardar" descarga la instancia en el formato de la sección 5, utilizable con `routeopt resolver`. "Cargar" abre una instancia con coordenadas geográficas; si trae matriz, se ignora y se avisa. "Exportar resultados" descarga la lista de resultados con el formato del modo `experimento`.
- **Cambios:** mover, agregar o eliminar una ubicación descarta los resultados, porque ya no corresponden a la instancia. Cambiar un nombre los conserva.
- **Límite:** con clics o al azar se pueden colocar hasta 200 clientes, cantidad configurable. El límite no se aplica a una instancia cargada desde un archivo, que se muestra completa; si la supera, ya no se pueden agregar más clientes.

Si el mapa no se puede mostrar (falta la configuración, Google rechaza la clave o no hay conexión), la página lo avisa en el lugar del mapa. Aun así permite cargar una instancia desde un archivo y resolverla.

Página "Experimentos":

- **Archivo:** "Cargar resultados" abre un archivo del modo `experimento` (por ejemplo `resultados/final.json`) o uno exportado desde la página "Rutas". Se lee en el navegador, sin pasar por el servidor. Si no es válido, la página muestra el motivo y conserva lo que estaba cargado.
- **Resumen:** los registros se agrupan por número de clientes y algoritmo. Cada valor es la mediana entre las instancias de ese tamaño que el algoritmo completó.
- **Gráficas:** tiempo, memoria y operaciones, con el eje vertical logarítmico, y desviación de los dos aproximados, con el eje vertical lineal desde cero. Cada algoritmo tiene siempre el mismo color y su nombre junto al último punto de su línea, salvo que ahí tape otros datos; la leyenda los nombra a todos. El eje de clientes es logarítmico cuando el mayor tamaño es al menos 10 veces el menor. Las líneas verticales separan los tramos de la recomendación (sección 7). El subtítulo de cada gráfica indica qué ejes son logarítmicos para el archivo cargado. Al pasar el puntero se ven los valores de todos los algoritmos en ese tamaño y el motivo de los que no se ejecutaron.
- **Desviación:** la línea se corta donde cambia la referencia (del óptimo a la mejor ruta encontrada), porque los valores de uno y otro lado no son comparables.
- **Tabla:** una fila por tamaño, con su tramo y su referencia, y una columna por algoritmo. Se elige la métrica que muestra. Se resalta la celda del algoritmo recomendado para cada tramo; un algoritmo que no se ejecutó muestra el motivo, por ejemplo "Límite excedido".
- **Exportar:** cada gráfica como imagen PNG, a doble resolución y con fondo blanco. El título no forma parte de la imagen: en el informe va como pie de figura. La tabla, con todas las métricas, se exporta en CSV (UTF-8, coma como separador y punto decimal), con una línea por tamaño y algoritmo.
- **Colores:** los cuatro se comprobaron con un validador de paletas para las formas más comunes de daltonismo. Dos contrastan poco con el fondo blanco, por eso cada línea lleva su nombre y los valores están en la tabla.

En las dos páginas, cada color de la interfaz tiene un solo significado: azul para la acción principal, los clientes y el algoritmo recomendado (también la celda resaltada de la tabla resumen), naranja para la ruta dibujada en el mapa y tinta para el almacén. El relleno azul sólido se reserva para la acción principal ("Resolver", "Cargar resultados…") y los marcadores del mapa; los botones secundarios son grises y los identificadores de los clientes fuera del mapa usan un azul claro. Los colores de texto tienen al menos 4.5:1 de contraste; están definidos como variables al comienzo de `web/css/estilos.css`.

### `POST /api/ejecuciones`

Ejecuta uno o varios algoritmos sobre una instancia. El cuerpo es un objeto JSON:

| Campo | Contenido |
| ----- | --------- |
| `instancia` | Obligatorio. Una instancia en el formato de entrada (sección 5). |
| `algoritmos` | Opcional. Lista con uno o más de `backtracking`, `heldkarp`, `primdfs` y `nearest`. Si falta, se ejecutan los cuatro. |

Los campos desconocidos se rechazan. Los algoritmos se ejecutan una sola vez, sin repetir y en el orden habitual, sin importar el orden de la lista.

Respuesta `200` (ejemplo con `data/instancias/reales/ejemplo_lima_n5.json` y `"algoritmos": ["heldkarp"]`; números redondeados):

```json
{
  "instancia": "ejemplo_lima_n5",
  "clientes": 5,
  "recomendacion": {
    "algoritmo": "Backtracking",
    "categoria": "pequena",
    "motivo": "Instancia pequeña (hasta 10 clientes): obtiene la ruta óptima en milisegundos con memoria mínima"
  },
  "resultados": [
    {
      "instancia": "ejemplo_lima_n5",
      "algoritmo": "HeldKarp",
      "estado": "Completado",
      "ruta": [0, 5, 2, 1, 3, 4, 0],
      "costoTotal": 27363.0356,
      "metricas": { "tiempoMs": 0.0127, "memoriaBytes": 1468, "operaciones": 170, "estadosProcesados": 80 },
      "mensaje": null,
      "clientes": 5,
      "repeticiones": 1,
      "tipoReferencia": "optimo",
      "costoReferencia": 27363.0356,
      "desviacionPct": 0.0
    }
  ]
}
```

- `recomendacion` es la de la sección 7. Depende solo del tamaño, no de los algoritmos pedidos.
- Cada elemento de `resultados` es un registro de experimento (sección 9, modo `experimento`) con una sola medición. La referencia y la desviación se calculan entre los algoritmos pedidos: sin un exacto, la referencia es `mejorConocida`.
- `NoAplicable` y `LimiteExcedido` son resultados normales dentro de una respuesta `200`.

Errores, siempre con el cuerpo `{ "errores": ["..."] }`:

| Código | Causa |
| ------ | ----- |
| `400` | JSON mal formado, campos desconocidos, instancia inválida o algoritmo desconocido. Se informan todos los errores de la solicitud juntos. |
| `404` | Ruta o método inexistente bajo `/api/`. |
| `413` | Cuerpo de más de 16 MB. |
| `500` | Fallo inesperado, por ejemplo algoritmos exactos que no coinciden. |

### `GET /api/health`

Indica que el servidor está activo. Responde `200` con `{ "estado": "ok" }`.

## 12. Integración geográfica (etapa final)

La integración con Google Maps Platform es obligatoria en la etapa final, pero solo aporta el mapa y las coordenadas de las ubicaciones. Las distancias las calcula el motor en C++ en línea recta (sección 5), el orden de visita lo deciden los algoritmos y la ruta se dibuja con segmentos rectos entre paradas: no se usan distancias ni trazados por calles.

De Google Maps Platform solo se usa Maps JavaScript API, que el navegador carga desde los servidores de Google: el mapa, los marcadores y las líneas. El servidor en C++ nunca se conecta a Internet.

Configuración local, en `web/config.js`:

| Campo | Contenido |
| ----- | --------- |
| `claveGoogleMaps` | Clave de la API de Google Maps. |
| `centroInicial`, `zoomInicial` | Zona que muestra el mapa al abrir la página (por defecto, Lima). |
| `maxClientes` | Máximo de clientes que se pueden colocar en el mapa con clics o al azar (por defecto, 200). No limita las instancias cargadas desde un archivo. |

`web/config.js` no se versiona, porque contiene la clave: está en `.gitignore` y se crea copiando `web/config.ejemplo.js`. La copia entregada (sección 13) sí lo incluye, para que el mapa funcione al evaluar el sistema. El proyecto se probó con una clave de demostración de Google Maps Platform ("Maps Demo Key"), que no requiere facturación y tiene una cuota diaria. El mapa usa el identificador de prueba `DEMO_MAP_ID`, necesario para los marcadores.

La interfaz web requiere conexión a Internet, permitida en la entrega final. La línea de comandos sigue funcionando sin conexión con las instancias guardadas.

## 13. Estado del proyecto

Las tablas indican dónde se encuentra cada criterio de la rúbrica en el código, los datos, las pruebas y esta especificación.

### Avance 2

| Criterio de la rúbrica | Dónde se encuentra |
| ---------------------- | ------------------ |
| 1. Carga de nodos y matrices de distancia | `src/io/JsonInstancia.*`, `data/instancias/`, `test_json` |
| 2. Construcción y validación del grafo | `src/core/Grafo.*`, `src/core/Validacion.*`, `test_validacion` |
| 3. Backtracking y Held-Karp | `src/algorithms/Backtracking.cpp`, `HeldKarp.cpp`, `test_exactos` |
| 4. MST + DFS y heurística | `src/algorithms/PrimDfs.cpp`, `NearestNeighbor.cpp`, `test_aproximados` |
| 5. Métricas y función de costo | `src/algorithms/Ejecucion.cpp`, `calcularCostoRuta` en `src/core/Validacion.cpp` |
| 6. Pilotos y resultados preliminares | `src/experiments/`, `data/instancias/piloto/` (24 instancias), `resultados/piloto.json`, `test_experimentos` |

### Etapa final

| Criterio de la rúbrica | Dónde se encuentra |
| ---------------------- | ------------------ |
| 1. Escenarios pequeños, medianos y grandes | `data/instancias/final/` (42 instancias de 5 a 1000 clientes), `data/instancias/reales/` (4 instancias de Lima y Callao), `resultados/final.json`, `resultados/reales.json` (sección 10) |
| 2. Optimización de implementaciones y selección de estrategia | Selección: `src/algorithms/Recomendacion.*`, `test_recomendacion` (sección 7). Optimización: repeticiones sin comprobaciones repetidas (sección 8); poda de Backtracking, Prim con arreglos en O(V²) y tabla de predecesores de 1 byte en Held-Karp (secciones 7 y 8) |
| 3. Comparación de algoritmos exactos, aproximados y heurísticos | Resultados principales (sección 10); gráficas y tabla resumen de la página "Experimentos", `web/experimentos.html` (sección 11) |
| 4. Validación experimental de rendimiento, memoria y calidad | Métricas de tiempo, memoria, operaciones y desviación (sección 8); coincidencia de Backtracking y Held-Karp en `test_exactos` y en cada corrida del modo `experimento` (sección 9) |
| 5. Conclusiones y recomendación técnica | Regla de recomendación por tamaño y su respaldo experimental (sección 7); diferencias entre aproximados en las instancias reales (sección 10) |
| 6. Redacción del informe final | Fuera del repositorio. El sistema aporta las gráficas en PNG y la tabla en CSV de la página "Experimentos", y las capturas de la interfaz |

Además de lo que pide la rúbrica, la etapa final agrega las distancias en línea recta entre coordenadas geográficas (sección 5), el servidor HTTP con su API y la interfaz web con Google Maps (secciones 11 y 12).

La copia entregada, `03 Programa.rar`, contiene la carpeta `RouteOpt`: los archivos del repositorio (sin el historial de Git), `build/routeopt.exe` compilado en Release y `web/config.js` con la clave.
