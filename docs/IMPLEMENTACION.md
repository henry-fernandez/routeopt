# Especificación de implementación de RouteOpt

## 1. Propósito y alcance

RouteOpt resuelve una variante del Problema del Viajante (TSP) para distribuir pedidos desde un único almacén:

- un almacén, que es el vértice 0, y un solo vehículo;
- cada cliente se visita exactamente una vez;
- el recorrido comienza y termina en el almacén;
- se minimiza la distancia total;
- no se consideran capacidad vehicular ni ventanas de tiempo.

`n` es el número de clientes; el grafo tiene `V = n + 1` vértices.

El sistema tiene tres partes: el motor en C++ (modelo, algoritmos, entrada y salida JSON y experimentos), la línea de comandos `routeopt` y un servidor HTTP local que entrega una interfaz web con Google Maps (secciones 11 y 12).

## 2. Tecnologías y arquitectura

- C++17 con la biblioteca estándar (STL), CMake y CTest.
- Monolito modular, sin bases de datos ni frameworks. Los algoritmos son implementaciones propias y no dependen de la interfaz ni de servicios externos.

| Dependencia | Versión | Dónde está | Uso |
| ----------- | ------- | ---------- | --- |
| nlohmann/json | 3.12.0 | `external/nlohmann/json.hpp` | Lectura y escritura de JSON |
| cpp-httplib | 0.64.0 | `external/httplib/httplib.h` | Servidor HTTP local; solo en `src/api/Servidor.cpp` y `tests/test_servidor.cpp` |
| Chart.js | 4.5.1 | `web/vendor/chart.umd.min.js` | Gráficas de la página "Experimentos" |
| Maps JavaScript API | — | La carga el navegador desde Google | Mapa de la página "Rutas" |

Las tres primeras tienen licencia MIT y están incluidas en el repositorio como un único archivo cada una, sin gestor de paquetes. Por eso el proyecto compila y la página "Experimentos" funciona sin Internet.

**Entorno de referencia:** Windows con g++ de MSYS2 UCRT64 y Ninja. `CMakePresets.json` define un único preset, `release`, que compila en `build/`. Con MinGW el enlace es estático (`-static`), así que el ejecutable funciona en computadoras sin MSYS2. cpp-httplib no prueba oficialmente MinGW; en este entorno compila sin avisos y funciona con el enlace estático.

## 3. Organización del proyecto

| Ruta               | Contenido                                 |
| ------------------ | ----------------------------------------- |
| `src/core/`        | Modelo de datos (`Modelo.h`), grafo y validaciones |
| `src/algorithms/`  | Los cuatro algoritmos, su ejecución común y la recomendación |
| `src/io/`          | Lectura y escritura de JSON               |
| `src/experiments/` | Generación de instancias y mediciones     |
| `src/api/`         | API HTTP (`Api`) y servidor local sobre cpp-httplib (`Servidor`) |
| `src/cli/`         | Línea de comandos: argumentos, tablas y códigos de salida |
| `src/main.cpp`     | Punto de entrada: solo llama a `src/cli/` |
| `web/`             | Interfaz web que entrega el servidor      |
| `tests/`           | Pruebas reproducibles                     |
| `data/instancias/` | Instancias de ejemplo y, en subcarpetas, las de los experimentos (`final/` y `reales/`) |
| `resultados/`      | Resultados de los experimentos            |
| `external/`        | Cabeceras de nlohmann/json y cpp-httplib  |

## 4. Modelo de datos

| Estructura | Campos |
| ---------- | ------ |
| `Ubicacion` | `id`, identificador único, y `nombre`, descriptivo: ambos `string` y obligatorios. `coordenadas`: posición `{x, y}` en `double`, opcional según `tipoCoordenadas`; en coordenadas geográficas, `x` es la longitud e `y` la latitud. |
| `Grafo` | `distancias`: matriz `vector<vector<double>>` de `V × V`, completa, simétrica o asimétrica. |
| `Instancia` | `id`, `ubicaciones` (el almacén en la posición 0), `grafo`, `unidadDistancia`, `tipoCoordenadas` (cartesianas, geográficas o ninguna) y `semilla`, opcional: la semilla con la que se generó. |
| `Metricas` | `tiempoMs`, `memoriaBytes`, `operaciones` y `estadosProcesados`, este último ausente cuando no corresponde (sección 8). |
| `Resultado` | `algoritmo`; `estado`; `ruta`, secuencia de posiciones de ubicaciones; `costoTotal`, si hay una ruta válida; `metricas`; y `mensaje`, que explica errores, restricciones o garantías. |

Estados: `Completado`, `NoAplicable`, `LimiteExcedido` y `Error`.

## 5. Formato de entrada JSON

| Campo              | Contenido                                           |
| ------------------ | --------------------------------------------------- |
| `id`               | Identificador de instancia                          |
| `unidadDistancia`  | `unidades`, `metros` o `kilometros`                 |
| `tipoCoordenadas`  | `cartesianas`, `geograficas` o `ninguna`            |
| `ubicaciones`      | Lista ordenada: almacén en la posición 0, clientes  |
| `matrizDistancias` | Opcional; matriz numérica `V × V`                   |
| `semilla`          | Opcional; semilla usada si la instancia fue generada |

Ejemplo, `data/instancias/ejemplo_n3.json`. No tiene matriz: las distancias se calculan con las coordenadas.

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

1. **Matriz importada:** si existe matriz, se usa directamente y prevalece sobre las coordenadas.
2. **Coordenadas cartesianas sin matriz:** distancias euclidianas en `double`, sin redondeo.
3. **Coordenadas geográficas sin matriz:** distancia en línea recta sobre la superficie terrestre, con la fórmula de haversine y una esfera de radio 6 371 008,8 m (radio medio de la Tierra). Las coordenadas están en grados decimales (`x` longitud, `y` latitud) y la unidad debe ser `metros` o `kilometros`; con `unidades`, la instancia se rechaza. Ejemplo: `data/instancias/reales/ejemplo_lima_n5.json`.

La distancia geográfica no sigue las calles: es simétrica y cumple la desigualdad triangular, así que Prim + DFS se aplica con su garantía. Si se necesitan distancias por calles, se pueden cargar como matriz importada.

Reglas:

- Con `cartesianas` o `geograficas`, todas las ubicaciones deben tener `coordenadas`. Con `ninguna`, la matriz es obligatoria y las coordenadas presentes no se usan.
- Los campos desconocidos se rechazan, para detectar erratas como `matrizDistancia`. Si una clave se repite en el mismo objeto, prevalece la última.
- Una instancia inválida se rechaza con todos los errores encontrados, no solo el primero.
- Al guardar, solo pueden omitir la matriz las instancias cuyas distancias se recalculan al cargarlas: cartesianas, o geográficas en metros o kilómetros.

## 6. Validaciones

### Instancias y grafos

- Debe existir un almacén y al menos un cliente.
- Los identificadores deben ser únicos y no vacíos, y los nombres, no vacíos. Un texto formado solo por espacios cuenta como vacío.
- La matriz debe ser cuadrada, de `V × V`, con todas las distancias finitas y no negativas, y ceros en la diagonal. No se admiten aristas faltantes, lo que garantiza que el grafo sea conexo.
- En coordenadas geográficas, la latitud (`y`) debe estar en [−90, 90] y la longitud (`x`) en [−180, 180].
- No se exige simetría.

### Rutas

Para `n` clientes, una ruta válida tiene `n + 2` elementos, comienza y termina en 0, incluye cada cliente exactamente una vez y no contiene índices inexistentes. Su costo se calcula siempre con la misma función, `calcularCostoRuta`.

### Tolerancia numérica

Dos valores `a` y `b` se consideran iguales si `|a − b| ≤ 1e-9 · max(1, |a|, |b|)`. Se aplica al comparar costos y al comprobar la simetría y la desigualdad triangular.

## 7. Algoritmos

Cada algoritmo es una función de `src/algorithms/Algoritmos.h` que recibe el grafo validado y devuelve su ruta con sus contadores. La función común `ejecutarAlgoritmo` valida el grafo, aplica los límites, mide el tiempo, valida la ruta, calcula su costo y devuelve un `Resultado`.

| Algoritmo        | Técnica                                         | Tiempo     | Espacio adicional |
| ---------------- | ----------------------------------------------- | ---------- | ----------------- |
| Backtracking     | Exploración recursiva con poda por costo parcial | O(n!)      | O(n)              |
| Held-Karp        | Programación dinámica con subconjuntos          | O(n² · 2ⁿ) | O(n · 2ⁿ)         |
| Prim + DFS       | MST y recorrido en profundidad (preorden)       | O(n²)      | O(n)              |
| Nearest Neighbor | Selección voraz del vecino más cercano          | O(n²)      | O(n)              |

- **Backtracking** (exacto): con el almacén fijo, explora los órdenes de clientes y abandona una rama cuando su costo parcial iguala o supera el mejor costo completo encontrado.
- **Held-Karp** (exacto): los estados son pares (subconjunto de clientes visitados, último cliente), y la ruta se reconstruye con una tabla de predecesores.
- **Prim + DFS** (aproximado): solo se aplica a matrices simétricas; con una asimétrica devuelve `NoAplicable`. `mensaje` indica si se cumple la desigualdad triangular, condición de su garantía de factor 2. Las dos comprobaciones se hacen antes de medir el tiempo, porque son propiedades de la instancia; la triangular es O(V³) y en instancias grandes tarda mucho más que el propio algoritmo. Prim usa la versión con arreglos, O(V²), adecuada para grafos completos, y el DFS visita los hijos en orden creciente.
- **Nearest Neighbor** (heurístico): parte del almacén y avanza al cliente no visitado más cercano. Funciona con matrices asimétricas, usando la distancia en el sentido del viaje.

Prim + DFS y Nearest Neighbor consultan la matriz exactamente `n(n + 1) / 2` veces y no tienen límite de tamaño.

### Desempates

Los empates se resuelven priorizando los índices menores, y cada algoritmo devuelve siempre la misma ruta para la misma instancia:

- **Backtracking** prueba los clientes en orden creciente y solo reemplaza la mejor ruta ante un costo estrictamente menor: con distancias iguales devuelve `0 1 2 3 0`. Con distancias decimales, una ruta y su inversa pueden diferir en el último decimal por redondeo, y se queda la de menor costo calculado; en `final_n0005_s1` devuelve `0 5 3 1 4 2 0` y no su inversa.
- **Held-Karp** elige el menor índice al guardar predecesores y al cerrar el ciclo, pero reconstruye la ruta desde el final, así que entre rutas óptimas puede devolver otra, a menudo la inversa.

Por eso la coincidencia entre los dos exactos se verifica sobre el costo óptimo, no sobre la ruta.

### Límites de ejecución

| Algoritmo    | Máximo de clientes |
| ------------ | ------------------ |
| Backtracking | 12                 |
| Held-Karp    | 20                 |

Por encima del límite, el algoritmo no se ejecuta y devuelve `LimiteExcedido`. En el conjunto final (sección 10), Backtracking con 12 clientes tardó entre 90 y 360 ms, y Held-Karp con 18, unos 160 ms y 40 MB.

### Recomendación de algoritmo

`recomendarAlgoritmo` (`src/algorithms/Recomendacion.h`) sugiere un algoritmo según el número de clientes:

| Tramo (`categoria`) | Clientes | Algoritmo | Motivo |
| ------------------- | -------- | --------- | ------ |
| `pequena` | 1 a 10 | Backtracking | Ruta óptima en milisegundos con memoria mínima. |
| `mediana` | 11 a 20 | Held-Karp | Ruta óptima mucho más rápido que Backtracking, a cambio de más memoria. |
| `grande` | Más de 20 | Nearest Neighbor | Los exactos no son viables. Prim + DFS es la alternativa con garantía de factor 2 si la matriz es simétrica y cumple la desigualdad triangular. |

La recomendación depende solo del tamaño: no ejecuta ningún algoritmo ni revisa la matriz. Los resultados del conjunto final (sección 10) respaldan los umbrales:

- **10 clientes:** Backtracking tarda unos 8 ms y usa 103 bytes. Con 12 tarda unos 145 ms, contra 1,4 ms de Held-Karp.
- **20 clientes:** Held-Karp tarda unos 0,8 s y usa 180 MB, en su límite de ejecución.
- **Más de 20:** en las 15 instancias simuladas grandes, Nearest Neighbor obtuvo una ruta más corta que Prim + DFS.

Held-Karp fue más rápido que Backtracking en todos los tamaños; Backtracking se recomienda en instancias pequeñas porque su tiempo es despreciable y su memoria, mínima. En las instancias reales de Lima, Nearest Neighbor no siempre supera a Prim + DFS (sección 10): la regla para instancias grandes es una preferencia general, no una garantía.

## 8. Instrumentación y comparación

- **Tiempo:** `std::chrono::steady_clock`, solo durante el algoritmo, sin lectura de archivos ni visualización. El reloj mide en pasos de 0,0001 ms, así que los tiempos menores de unos 0,01 ms (los aproximados en instancias pequeñas) son poco precisos; ahí conviene comparar las operaciones. Los tiempos varían entre corridas y equipos; las demás métricas son deterministas.
- **Repeticiones:** en un experimento, solo la primera ejecución de cada algoritmo pasa por `ejecutarAlgoritmo`. Las siguientes repiten únicamente la medición con `medirTiempoMs`, sin volver a validar el grafo ni a comprobar la simetría y la desigualdad triangular, que no cambian. Así la corrida del conjunto final bajó de 52 s a 26 s, con los mismos resultados.
- **Memoria:** estimación en bytes de las estructuras principales de cada algoritmo (tablas, rutas, marcas de visitados, árbol), sin la matriz de entrada, común a todos, ni la pila de llamadas recursivas, cuyo tamaño depende del compilador. Held-Karp usa una tabla de costos (`double`) y una de predecesores (1 byte) de `2ⁿ · n` posiciones: unos 40 MB con 18 clientes y 180 MB con 20.
- **Operaciones:** consultas a la matriz de distancias hechas por el algoritmo, contadas igual en los cuatro, sin el cálculo final del costo.
- **Estados procesados:** nodos explorados en Backtracking y estados (subconjunto, último cliente) calculados en Held-Karp; no existe en los aproximados.
- **Desviación:** diferencia porcentual con el óptimo demostrado o, si no lo hay, con la mejor solución encontrada, indicando cuál de las dos referencias se usó. Se calcula en el modo `experimento` y en la API, no en `resolver`.

## 9. Salida y ejecución

### Formato de salida JSON

Cada resultado contiene los campos de `Resultado` y el identificador de la instancia; la ruta usa posiciones de la lista de ubicaciones y los campos sin valor son `null`. Ejemplo de Held-Karp con la instancia de la sección 5 (costo redondeado; el tiempo varía entre corridas):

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

Backtracking devuelve la ruta inversa, `0 1 3 2 0`, con el mismo costo.

Con `NoAplicable`, `LimiteExcedido` o `Error`, `ruta` y `costoTotal` son `null` y `mensaje` explica el motivo. `metricas` es `null` si el algoritmo no llegó a ejecutarse; con `Error` después de ejecutarse, por ejemplo por una ruta inválida, se conservan las métricas medidas.

### Modos de ejecución

```
routeopt resolver <instancia.json> [--algoritmo NOMBRE] [--salida resultados.json]
routeopt experimento <carpeta> [--repeticiones N] [--salida resultados.json]
routeopt generar --clientes N --semilla S --salida instancia.json
routeopt servidor [--puerto N] [--web carpeta]
routeopt ayuda
```

Cada opción se indica una sola vez, y se rechazan las opciones que el modo no admite y los argumentos de más. `--salida` crea las carpetas que falten. Los valores numéricos son enteros sin signo.

**`resolver`** carga una instancia y ejecuta los algoritmos que indica `--algoritmo`: `backtracking`, `heldkarp`, `primdfs`, `nearest`, `recomendado` (solo el sugerido para su tamaño) o `todos` (por defecto). En consola muestra una tabla con estado, costo, tiempo, memoria, operaciones y estados de cada algoritmo (`-` si el dato no existe), las rutas con los `id` de las ubicaciones, los mensajes y, siempre, la recomendación con su motivo. `--salida` guarda la lista de resultados en el formato anterior, sin la recomendación.

**`experimento`** carga todos los archivos `.json` de la carpeta, sin entrar en subcarpetas y ordenados por nombre, y ejecuta los cuatro algoritmos sobre cada instancia. Se detiene si un archivo no se puede cargar o si dos tienen el mismo `id`; por eso los resultados se guardan fuera de esa carpeta.

- `--repeticiones`: mediciones de tiempo por algoritmo, al menos 1 (por defecto, 5); se informa la mediana. Los algoritmos que no se ejecutan no se repiten.
- Referencia de calidad de cada instancia: `optimo`, el costo de Backtracking o Held-Karp si alguno terminó (si ambos terminan con costos distintos, el experimento se detiene con un error); si ninguno terminó, `mejorConocida`, el menor costo encontrado.
- Desviación: `(costo − referencia) / referencia · 100`; no se calcula sin costo, sin referencia o con referencia 0.

Cada registro de `--salida` tiene los campos del resultado y, a continuación, los del experimento. Ejemplo de `resultados/final.json` (números redondeados):

```json
{
  "instancia": "final_n0005_s1",
  "algoritmo": "NearestNeighbor",
  "estado": "Completado",
  "ruta": [0, 5, 3, 4, 1, 2, 0],
  "costoTotal": 2839.0758,
  "metricas": { "tiempoMs": 0.0002, "memoriaBytes": 34, "operaciones": 15, "estadosProcesados": null },
  "mensaje": null,
  "clientes": 5,
  "repeticiones": 5,
  "tipoReferencia": "optimo",
  "costoReferencia": 2779.0071,
  "desviacionPct": 2.1615
}
```

`metricas.tiempoMs` es la mediana y `repeticiones` vale 0 si el algoritmo no se ejecutó. En consola se muestra una tabla con una fila por instancia y algoritmo, y los mensajes de los resultados con estado `Error`.

**`generar`** crea una instancia cartesiana con `--clientes` clientes (al menos 1) y la guarda sin matriz:

- coordenadas enteras en [0, 1000], obtenidas con `std::mt19937_64(semilla)` como el resto de dividir entre 1001. Ese generador produce la misma secuencia en cualquier compilador, cosa que `uniform_int_distribution` no garantiza;
- ids `ALM`, `C1`, `C2`…, nombres `Almacén central`, `Cliente 1`… y unidad `unidades`;
- el `id` de la instancia es el nombre del archivo sin extensión (`final_n0005_s1.json` → `final_n0005_s1`), y la semilla queda registrada.

**`servidor`** inicia el servidor HTTP de la sección 11 hasta que se interrumpe con Ctrl+C. `--puerto` va de 1 a 65535 (por defecto, 8080) y `--web` es la carpeta de la interfaz (por defecto, `web`, relativa a la carpeta desde donde se ejecuta). En consola muestra la dirección y una línea por cada llamada a la API, con el método, la ruta y el código de respuesta.

### Códigos de salida

| Código | Significado |
| ------ | ----------- |
| 0 | Ejecución correcta. `NoAplicable` y `LimiteExcedido` son respuestas esperadas, no errores. |
| 1 | Archivo o carpeta ilegible, JSON mal formado, instancia inválida (con todos sus errores), fallo al guardar, algún algoritmo con estado `Error`, exactos que no coinciden o, en el modo `servidor`, carpeta de la interfaz inexistente o puerto que no se puede abrir. |
| 2 | Argumentos incorrectos; se muestra además el modo de uso. |

En Windows, la consola usa UTF-8 mientras se ejecuta el programa, para mostrar bien las tildes, y se restaura al terminar.

## 10. Pruebas y experimentos

### Pruebas

Las pruebas son ejecutables propios registrados en CTest, sin frameworks externos. Usan las macros de `tests/Comprobar.h`: cada fallo indica archivo y línea, y la prueba termina con un código distinto de 0. Sus archivos temporales quedan en `build/`.

| Prueba | Qué comprueba |
| ------ | ------------- |
| `test_numerico` | Tolerancia numérica, textos del modelo y disponibilidad de nlohmann/json. |
| `test_validacion` | Matrices euclidiana y geográfica, simetría, desigualdad triangular, validación de grafos, instancias y rutas, y función de costo. |
| `test_json` | Formato de entrada (modalidades, coherencia, errores), ida y vuelta de instancias y formato de salida. |
| `test_exactos` | Backtracking y Held-Karp contra una fuerza bruta (hasta 8 clientes) y entre sí (hasta 10 clientes con matrices simétricas y asimétricas, y 12 con simétricas); límites, métricas, empates y determinismo. |
| `test_aproximados` | Prim + DFS (aplicabilidad, garantía de factor 2, mensaje sin garantía) y Nearest Neighbor (matrices asimétricas, desempates); operaciones `n(n + 1) / 2`. |
| `test_recomendacion` | Tramos de la recomendación (bordes en 10 y 20 clientes) y conversión de nombres de algoritmo. |
| `test_experimentos` | Generador (reproducibilidad y valores fijos de la semilla 1), carga de carpetas, mediana, referencias, desviaciones, repeticiones, selección de algoritmos y JSON del experimento. |
| `test_cli` | Los modos de la línea de comandos: consola, archivos JSON, errores de uso y de archivo, y códigos de salida. Del modo `servidor`, solo los errores previos a abrir el puerto. |
| `test_api` | Lógica de la API sin abrir un puerto: ejecución completa, selección de algoritmos, estados, instancia geográfica y errores de la solicitud. |
| `test_servidor` | El servidor real en un puerto libre de `127.0.0.1`: rutas, códigos, tipos de contenido, archivos de la interfaz, carpeta inexistente y puerto ocupado. |
| `routeopt_resolver`, `routeopt_sin_argumentos` | El ejecutable real: termina bien con `ejemplo_n3.json` y falla sin argumentos. |

La interfaz web se verificó a mano en el navegador; el servidor y la API que usa están cubiertos por `test_servidor` y `test_api`.

### Experimentos

| Conjunto | Instancias | Clientes | Resultados |
| -------- | ---------- | -------- | ---------- |
| Final | 42 en `data/instancias/final/` | 5 a 1000 | `resultados/final.json` (168 registros) |
| Reales | 4 en `data/instancias/reales/` | 5, 8, 15 y 30 | `resultados/reales.json` (16 registros) |

El conjunto final cubre instancias pequeñas, medianas y grandes, de 5 a 1000 clientes, generadas al azar; el de reales usa coordenadas de distritos de Lima y Callao.

Método:

- Las instancias simuladas se generaron una vez con `routeopt generar`, 3 por tamaño (semillas 1, 2 y 3), y se guardaron con su semilla. Los experimentos leen esos archivos, así que los resultados no dependen del compilador.
- Cada algoritmo se ejecuta 5 veces por instancia y se informa la mediana del tiempo. Al repetir una corrida solo cambian los tiempos.
- Se ejecutan los cuatro algoritmos en todas las instancias; por encima de su límite (sección 7), un exacto queda registrado como `LimiteExcedido`.
- Las mediciones usan la compilación Release del entorno de referencia (sección 2).

| Grupo    | Clientes                 | Algoritmos que se ejecutan |
| -------- | ------------------------ | -------------------------- |
| Pequeñas | 5, 7, 9 y 10             | Los cuatro |
| Medianas | 12, 14, 16, 18 y 20 | Held-Karp, Prim + DFS y Nearest Neighbor; Backtracking solo con 12 |
| Grandes  | 50, 100, 200, 500 y 1000 | Prim + DFS y Nearest Neighbor |

Las instancias se generaron con estos comandos (PowerShell, desde la raíz del proyecto), que las vuelven a producir idénticas. El número de clientes lleva cuatro dígitos (`n0005`), para que el orden por nombre coincida con el orden por tamaño.

```powershell
foreach ($n in 5, 7, 9, 10, 12, 14, 16, 18, 20, 50, 100, 200, 500, 1000) { foreach ($s in 1, 2, 3) {
    .\build\routeopt generar --clientes $n --semilla $s --salida ("data\instancias\final\final_n{0:D4}_s{1}.json" -f $n, $s) } }
```

Las instancias reales tienen un centro de distribución en Santa Anita y clientes en distritos de Lima y Callao, con las coordenadas aproximadas del centro de cada distrito y distancias en línea recta. `lima_n08`, `lima_n15` y `lima_n30` son anidadas: cada una contiene los clientes de la anterior. `ejemplo_lima_n5` es el ejemplo de la sección 5.

Los resultados se obtuvieron con:

```
.\build\routeopt experimento data\instancias\final --salida resultados\final.json
.\build\routeopt experimento data\instancias\reales --salida resultados\reales.json
```

La corrida del conjunto final tarda unos 26 s, sobre todo por Held-Karp con 20 clientes y la comprobación de la desigualdad triangular con 1000.

### Resultados principales

Desviación de los aproximados en `resultados/final.json`:

| Grupo | Prim + DFS | Nearest Neighbor |
| ----- | ---------- | ---------------- |
| Pequeñas | 18,1 % sobre el óptimo en promedio (máximo 34,3 %) | 2,8 % en promedio (máximo 13,3 %) |
| Medianas | 20,3 % en promedio (máximo 32,9 %) | 15,0 % en promedio (máximo 27,3 %) |
| Grandes | Entre 11,1 % y 25,9 % más larga que la de Nearest Neighbor | La mejor ruta encontrada en las 15 instancias |

- En las instancias grandes no hay óptimo conocido: la referencia es la mejor ruta encontrada, así que la desviación solo compara los dos aproximados entre sí.
- Con 1000 clientes, Prim + DFS tarda unos 4,4 ms y Nearest Neighbor unos 1,6 ms; la comprobación de la desigualdad triangular, que no forma parte del algoritmo, tarda unos 2 s.
- En `resultados/reales.json` el orden entre los aproximados cambia: con 8 y 15 clientes Prim + DFS quedó más cerca del óptimo (29,2 % y 12,4 %) que Nearest Neighbor (33,0 % y 33,5 %), y con 30 clientes Nearest Neighbor fue mejor por 0,6 %.

La página "Experimentos" de la interfaz (sección 11) muestra las gráficas y la tabla resumen de estos archivos, y las exporta como PNG y CSV.

## 11. Interfaz web y API HTTP

El servidor HTTP local, que se inicia con `routeopt servidor`:

- escucha solo en `127.0.0.1`, así que no acepta conexiones de otras computadoras;
- entrega los archivos de la carpeta de la interfaz desde la raíz (`/` es `index.html`);
- atiende la API bajo `/api/`, sin sesiones: cada solicitud es independiente.

La lógica de la API está en `src/api/Api.*` y no depende de la biblioteca HTTP; `src/api/Servidor.*` la conecta con cpp-httplib. El motor algorítmico no depende de ninguna de las dos.

### Interfaz web

Está escrita en HTML, CSS y JavaScript con módulos ES, sin frameworks ni paso de compilación. Tiene dos páginas, enlazadas desde la cabecera:

| Archivo | Contenido |
| ------- | --------- |
| `index.html`, `js/app.js` | Página "Rutas": estructura, estado (ubicaciones y resultados) y controles |
| `js/mapa.js` | Carga de Google Maps, marcadores y dibujo de la ruta |
| `js/instancia.js` | Nombres de las ubicaciones y conversión desde y hacia el formato de la sección 5 |
| `js/api.js` | Llamada a `POST /api/ejecuciones` y sus errores |
| `js/resultados.js` | Resumen, recomendación, tabla y ruta de la página "Rutas"; nombres de los algoritmos y formato de los números |
| `experimentos.html`, `js/experimentos.js` | Página "Experimentos": estructura, métricas y tabla resumen |
| `js/agregacion.js` | Lectura del archivo de resultados, medianas por tamaño y algoritmo, y CSV |
| `js/graficas.js` | Gráficas de líneas con Chart.js |
| `js/descargas.js` | Descarga de los archivos que generan las dos páginas |
| `css/estilos.css` | Estilos de las dos páginas |
| `fonts/` | Tipografía DM Sans (de `@fontsource-variable/dm-sans` 5.3.0) y su licencia, SIL Open Font License 1.1 |
| `vendor/chart.umd.min.js` | Chart.js 4.5.1 |
| `config.ejemplo.js` | Plantilla de la configuración local (sección 12) |

Página "Rutas":

- **Ubicaciones:** cada clic en el mapa agrega una; la primera es el almacén (`ALM`) y las siguientes, los clientes (`C1`, `C2`…). El `id` depende de la posición, así que al eliminar una ubicación las siguientes se renumeran. Los nombres se pueden editar y los marcadores, arrastrar. «Agregar al azar» coloca clientes dentro de la zona visible del mapa, sin distinguir tierra de agua.
- **Resolver:** envía la instancia sin matriz, con `tipoCoordenadas` = `geograficas` y `unidadDistancia` = `metros`, junto con los algoritmos marcados.
- **Resultados:** la distancia de la ruta dibujada y cuánto supera a la referencia, la recomendación con su motivo, la tabla comparativa y los mensajes de cada algoritmo. La tabla agrupa las columnas en "Resultado" (costo en km y desviación) y "Rendimiento" (tiempo, memoria, operaciones y estados). Al elegir una fila se dibuja esa ruta; al principio se muestra la del algoritmo recomendado si completó o, si no, la de menor costo.
- **Etiquetas de calidad:** "Óptimo" marca la ruta de un algoritmo exacto que completó, o una aproximada cuyo costo iguala ese óptimo (tolerancia de la sección 6). "hasta 2×" marca a Prim + DFS cuando su mensaje confirma que se cumple la desigualdad triangular.
- **Ruta:** segmentos rectos entre paradas consecutivas, con una flecha que indica el sentido; cada marcador muestra su lugar en el orden de visita.
- **Archivos:** «Guardar» descarga la instancia en el formato de la sección 5, utilizable con `routeopt resolver`. «Cargar…» abre una instancia con coordenadas geográficas; si trae matriz, se ignora y se avisa. «Exportar resultados (JSON)» descarga los resultados con el formato del modo `experimento`.
- **Cambios:** mover, agregar o eliminar una ubicación descarta los resultados, porque ya no corresponden a la instancia; cambiar un nombre los conserva.
- **Límite:** con clics o al azar se pueden colocar hasta 200 clientes (valor configurable). Una instancia cargada desde un archivo se muestra completa aunque lo supere.
- **Distribución:** en escritorio, el panel de controles queda fijo a la izquierda y el mapa ocupa el resto de la pantalla, salvo una franja inferior con la distancia de la ruta y la recomendación; la tabla y los mensajes siguen debajo. En pantallas angostas hay una sola columna, con el mapa primero.

Si el mapa no se puede mostrar (falta la configuración, Google rechaza la clave o no hay conexión), la página lo avisa en su lugar y aun así permite cargar una instancia desde un archivo y resolverla.

Página "Experimentos":

- **Archivo:** «Cargar resultados…» abre un archivo del modo `experimento` o uno exportado desde la página "Rutas". Se lee en el navegador, sin pasar por el servidor; si no es válido, se muestra el motivo y se conserva lo que estaba cargado.
- **Resumen:** los registros se agrupan por número de clientes y algoritmo; cada valor es la mediana entre las instancias de ese tamaño que el algoritmo completó.
- **Gráficas:** tiempo, memoria y operaciones con el eje vertical logarítmico, y desviación de los aproximados con el eje lineal desde cero. El eje de clientes es logarítmico cuando el mayor tamaño es al menos 10 veces el menor. Unas líneas verticales separan los tramos de la recomendación, y la línea de desviación se corta donde la referencia pasa del óptimo a la mejor ruta encontrada, porque esos valores no son comparables. Cada algoritmo tiene un color fijo, distinguible con las formas más comunes de daltonismo, y su nombre junto a la línea. Al pasar el puntero se ven los valores de todos los algoritmos en ese tamaño.
- **Tabla:** una fila por tamaño, con su tramo y su referencia, y una columna por algoritmo con la métrica elegida. Se resalta el algoritmo recomendado en cada tramo, y un algoritmo que no se ejecutó muestra el motivo, por ejemplo "Límite excedido".
- **Exportar:** cada gráfica como imagen PNG, a doble resolución, con fondo blanco y sin título; la tabla con todas las métricas como CSV (UTF-8, coma como separador y punto decimal), con una línea por tamaño y algoritmo.

### `POST /api/ejecuciones`

Ejecuta uno o varios algoritmos sobre una instancia. El cuerpo es un objeto JSON:

| Campo | Contenido |
| ----- | --------- |
| `instancia` | Obligatorio. Una instancia en el formato de entrada (sección 5). |
| `algoritmos` | Opcional. Lista con uno o más de `backtracking`, `heldkarp`, `primdfs` y `nearest`. Si falta, se ejecutan los cuatro. |

Los campos desconocidos se rechazan. Los algoritmos se ejecutan una sola vez cada uno y en el orden habitual, sin importar el orden de la lista.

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

- `recomendacion` es la de la sección 7 y depende solo del tamaño, no de los algoritmos pedidos.
- Cada elemento de `resultados` es un registro de experimento (sección 9) con una sola medición. La referencia y la desviación se calculan entre los algoritmos pedidos: sin un exacto, la referencia es `mejorConocida`.
- `NoAplicable` y `LimiteExcedido` son resultados normales dentro de una respuesta `200`.

Errores, siempre con el cuerpo `{ "errores": ["..."] }`:

| Código | Causa |
| ------ | ----- |
| `400` | JSON mal formado, campos desconocidos, instancia inválida o algoritmo desconocido; se informan todos los errores juntos. |
| `404` | Ruta o método inexistente bajo `/api/`. |
| `413` | Cuerpo de más de 16 MB. |
| `500` | Fallo inesperado, por ejemplo algoritmos exactos que no coinciden. |

### `GET /api/health`

Indica que el servidor está activo: responde `200` con `{ "estado": "ok" }`.

## 12. Integración con Google Maps

Google Maps Platform solo aporta el mapa y las coordenadas de las ubicaciones. Las distancias las calcula el motor en C++ en línea recta (sección 5), el orden de visita lo deciden los algoritmos y la ruta se dibuja con segmentos rectos: no se usan distancias ni trazados por calles. Solo se usa Maps JavaScript API, que el navegador carga desde Google; el servidor en C++ nunca se conecta a Internet.

La configuración local está en `web/config.js`:

| Campo | Contenido |
| ----- | --------- |
| `claveGoogleMaps` | Clave de la API de Google Maps. |
| `centroInicial`, `zoomInicial` | Zona que muestra el mapa al abrir la página (por defecto, Lima). |
| `maxClientes` | Máximo de clientes que se pueden colocar en el mapa con clics o al azar (por defecto, 200). No limita las instancias cargadas desde un archivo. |

Como contiene la clave, `web/config.js` no está en el repositorio (`.gitignore`) y se crea copiando `web/config.ejemplo.js`. `03 Programa.rar` sí lo incluye, así que el mapa funciona sin configurar nada. La clave es de demostración ("Maps Demo Key"): no requiere facturación y tiene una cuota diaria. El mapa usa el identificador de prueba `DEMO_MAP_ID`, necesario para los marcadores.

La interfaz web necesita conexión a Internet; la línea de comandos funciona sin conexión.
