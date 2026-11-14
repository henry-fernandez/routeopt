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

Notación: `n` es el número de clientes. El grafo tiene `V = n + 1` vértices.

### Prioridad del Avance 2

Implementar un prototipo algorítmico funcional en C++ que incluya carga y validación de instancias, cuatro algoritmos, métricas y pruebas piloto reproducibles.

La interfaz web, la API HTTP y la integración geográfica corresponden a una versión posterior. Los contratos de este documento se diseñan para reutilizarse en esa versión sin cambios.

## 2. Tecnologías y arquitectura

- Lenguaje: C++17.
- Biblioteca estándar: STL.
- Construcción: CMake.
- Pruebas: CTest.
- Control de versiones: Git.
- Entrada y salida estructurada: JSON mediante nlohmann/json.
- Arquitectura: monolito modular.

nlohmann/json se incorpora como un único archivo de cabecera copiado en `external/` (versión 3.12.0). El proyecto debe compilar sin acceso a Internet.

### Entorno de referencia

- Compilador: g++ de MSYS2 UCRT64, con generador Ninja.
- Configuración compartida en `CMakePresets.json`: un único preset `release` que compila en `build/`.
- Con MinGW el enlace es estático (`-static`): el ejecutable no depende de las DLL de MSYS2 y funciona en computadoras sin el compilador instalado.

No se utilizará una base de datos ni un framework complejo para la aplicación.

Los algoritmos serán implementaciones propias y permanecerán independientes de la interfaz y de servicios externos.

## 3. Organización del proyecto

Estructura inicial propuesta, sujeta a ajustes durante la implementación:

| Ruta               | Responsabilidad                           |
| ------------------ | ----------------------------------------- |
| `src/core/`        | Modelo de datos, grafo y validaciones     |
| `src/algorithms/`  | Implementaciones de los cuatro algoritmos |
| `src/io/`          | Lectura y escritura de JSON               |
| `src/experiments/` | Generación de instancias y mediciones     |
| `src/cli/`         | Línea de comandos: argumentos, tablas y códigos de salida |
| `src/main.cpp`     | Punto de entrada: solo llama a `src/cli/` |
| `tests/`           | Pruebas reproducibles                     |
| `data/instancias/` | Instancias de referencia                  |
| `data/instancias/piloto/` | Instancias piloto generadas        |
| `external/`        | Cabecera de nlohmann/json                 |
| `frontend/`        | Interfaz web, en una versión posterior    |

Las estructuras compartidas se definirán en `Modelo.h`. Las funciones de grafos y validación tendrán implementaciones separadas cuando resulte necesario.

No crear archivos o capas adicionales sin una responsabilidad concreta.

## 4. Modelo de datos

### Ubicacion

- `id`: identificador único, `string`, obligatorio.
- `nombre`: nombre descriptivo, `string`, obligatorio.
- `coordenadas`: posición `{x, y}` con valores `double`; opcional según `tipoCoordenadas`.

Las coordenadas podrán ser cartesianas o geográficas. Para estas últimas, `x` representa longitud e `y` latitud.

### Grafo

- `distancias`: matriz `vector<vector<double>>` de tamaño `V × V`.

La matriz es la representación principal del grafo. Es completa y puede ser simétrica o asimétrica.

### Instancia

- `id`: identificador de la instancia.
- `ubicaciones`: lista de ubicaciones.
- `grafo`: matriz de distancias.
- `unidadDistancia`: unidad utilizada.
- `tipoCoordenadas`: cartesianas, geográficas o ninguna.

La posición 0 de las ubicaciones corresponde al almacén.

### Metricas

- `tiempoMs`: tiempo de procesamiento algorítmico.
- `memoriaBytes`: estimación de la memoria de las estructuras principales del algoritmo.
- `operaciones`: consultas a la matriz de distancias.
- `estadosProcesados`: estados explorados; ausente cuando no corresponde.

### Resultado

- `algoritmo`: método ejecutado.
- `estado`: situación de la ejecución.
- `ruta`: secuencia de posiciones de ubicaciones.
- `costoTotal`: distancia total, si existe una ruta válida.
- `metricas`: mediciones de ejecución.
- `mensaje`: explicación de errores, restricciones o garantías.

Estados: `Completado`, `NoAplicable`, `LimiteExcedido` y `Error`.

## 5. Contrato de entrada JSON

| Campo              | Contenido                                           |
| ------------------ | --------------------------------------------------- |
| `id`               | Identificador de instancia                          |
| `unidadDistancia`  | `unidades`, `metros` o `kilometros`                 |
| `tipoCoordenadas`  | `cartesianas`, `geograficas` o `ninguna`            |
| `ubicaciones`      | Lista ordenada: almacén en la posición 0, clientes  |
| `matrizDistancias` | Matriz numérica `V × V`, cuando esté disponible     |
| `semilla`          | Opcional; semilla usada si la instancia fue generada |

Ejemplo:

```json
{
  "id": "piloto_n3_s42",
  "unidadDistancia": "unidades",
  "tipoCoordenadas": "cartesianas",
  "semilla": 42,
  "ubicaciones": [
    { "id": "ALM", "nombre": "Almacén central", "coordenadas": { "x": 0.0, "y": 0.0 } },
    { "id": "C1", "nombre": "Bodega Norte", "coordenadas": { "x": 2.0, "y": 7.5 } },
    { "id": "C2", "nombre": "Tienda Sur", "coordenadas": { "x": -3.0, "y": -4.0 } },
    { "id": "C3", "nombre": "Mercado Este", "coordenadas": { "x": 6.0, "y": 1.0 } }
  ]
}
```

Se admitirán dos modalidades:

1. **Matriz importada:** la matriz proporcionada se utiliza directamente.
2. **Coordenadas cartesianas:** si no existe matriz, se calculan distancias euclidianas en `double`, sin redondeo.

Reglas de coherencia:

- Si `tipoCoordenadas` es `cartesianas` o `geograficas`, todas las ubicaciones deben tener `coordenadas`.
- Si `tipoCoordenadas` es `ninguna`, la matriz es obligatoria.
- Las coordenadas geográficas sin matriz no generan distancias; la instancia se rechaza. Las distancias viales corresponden a la integración geográfica posterior.
- Cuando existan matriz y coordenadas, prevalece la matriz.
- Con `tipoCoordenadas` = `ninguna`, las coordenadas presentes se conservan, pero no se usan.

Reglas de lectura:

- Los campos desconocidos se rechazan, para detectar erratas como `matrizDistancia`.
- Si una clave aparece repetida en el mismo objeto, prevalece la última, como hace nlohmann/json.
- Una instancia inválida se rechaza informando todos los errores encontrados, no solo el primero.
- Al guardar, solo las instancias con coordenadas cartesianas pueden omitir la matriz, porque se recalcula al cargarlas.

JSON será el formato estructurado de importación, intercambio y exportación. CSV queda fuera del alcance del Avance 2.

## 6. Validaciones

### Instancias y grafos

- Debe existir un almacén y al menos un cliente.
- Los identificadores deben ser únicos y no vacíos; los nombres, no vacíos. Un texto formado solo por espacios cuenta como vacío.
- La matriz debe ser cuadrada y de tamaño `V × V`.
- La matriz debe ser completa: todas las distancias finitas y no negativas. No se admiten aristas faltantes.
- La diagonal principal debe contener ceros.

No se exige simetría para el modelo general. Dijkstra como preprocesamiento de grafos incompletos queda fuera del alcance.

### Rutas

Para `n` clientes, una ruta válida tendrá `n + 2` elementos.

- Debe comenzar y terminar en 0.
- Debe incluir todos los clientes exactamente una vez.
- No debe contener índices inexistentes.
- Su costo se calculará con una función compartida.

### Tolerancia numérica

Dos valores `a` y `b` se consideran iguales si:

```
|a − b| ≤ 1e-9 · max(1, |a|, |b|)
```

Se aplica a la comparación de costos y a las comprobaciones de simetría y desigualdad triangular.

## 7. Contratos algorítmicos

Los cuatro algoritmos reciben un grafo validado mediante una referencia constante y devuelven su ruta con sus contadores. El envoltorio común `ejecutarAlgoritmo` convierte esa salida en un `Resultado`: es el único punto que valida el grafo, aplica los límites, mide el tiempo, valida la ruta y calcula su costo.

No utilizarán clases base, herencia ni patrones de diseño innecesarios.

| Algoritmo        | Técnica                                         | Tiempo     | Espacio adicional |
| ---------------- | ----------------------------------------------- | ---------- | ----------------- |
| Backtracking     | Exploración recursiva con poda por costo parcial | O(n!)      | O(n)              |
| Held-Karp        | Programación dinámica con subconjuntos          | O(n² · 2ⁿ) | O(n · 2ⁿ)         |
| Prim + DFS       | MST y recorrido en profundidad (preorden)       | O(n²)      | O(n)              |
| Nearest Neighbor | Selección voraz del vecino más cercano          | O(n²)      | O(n)              |

Backtracking y Held-Karp deberán obtener soluciones óptimas cuando completen su ejecución.

**Backtracking:** con el almacén fijo, explora órdenes de clientes. Una rama se abandona cuando su costo parcial es mayor o igual que el mejor costo completo encontrado.

**Held-Karp:** los estados son pares (subconjunto de clientes visitados, último cliente). Reconstruye la ruta a partir de la tabla de predecesores.

**Prim + DFS:** solo se aplica a matrices simétricas; con una matriz asimétrica devuelve `NoAplicable`. Con una matriz simétrica se ejecuta siempre, y `mensaje` indica si se cumple la desigualdad triangular, condición para la garantía de aproximación de factor 2. Ambas comprobaciones (la triangular es O(V³)) se hacen antes de medir el tiempo, porque son propiedades de la instancia y no parte del algoritmo. Prim usa la versión con arreglos, O(V²), adecuada para grafos completos; el DFS en preorden visita los hijos en orden creciente.

**Nearest Neighbor:** comienza siempre en el almacén y avanza al cliente no visitado más cercano. Funciona con matrices asimétricas, usando la distancia en el sentido del viaje.

Prim + DFS y Nearest Neighbor consultan la matriz exactamente `n(n + 1) / 2` veces y no tienen límite de tamaño.

Los empates se resuelven determinísticamente, priorizando índices menores en cada decisión del algoritmo:

- **Backtracking** prueba los clientes en orden creciente y solo reemplaza la mejor ruta ante una mejora estricta: entre rutas óptimas devuelve la primera en orden creciente (por ejemplo, `0 1 2 3 0`).
- **Held-Karp** elige el menor índice al guardar predecesores y al cerrar el ciclo, pero reconstruye la ruta desde el final hacia atrás: entre rutas óptimas puede devolver otra distinta, a menudo la inversa (por ejemplo, `0 3 2 1 0`).

Ambos devuelven siempre la misma ruta para la misma instancia. La coincidencia entre algoritmos exactos se verifica sobre el costo óptimo, no sobre la ruta.

### Límites de ejecución

| Algoritmo    | Máximo de clientes |
| ------------ | ------------------ |
| Backtracking | 12                 |
| Held-Karp    | 20                 |

Si `n` supera el límite, el algoritmo no se ejecuta y devuelve `LimiteExcedido`. Los límites podrán ajustarse según las mediciones piloto.

## 8. Instrumentación y comparación

- **Tiempo:** `std::chrono::steady_clock`.
- **Memoria:** estimación en bytes de las estructuras principales de cada algoritmo (tablas, rutas, marcas de visitados, árbol). Se excluye la matriz de entrada, común a todos. En Backtracking y en el DFS de Prim no se incluye la pila de llamadas recursivas, cuyo tamaño por llamada depende del compilador. Held-Karp usa una tabla de costos (`double`) y una de predecesores (1 byte) de `2ⁿ · n` posiciones: unos 40 MB con 18 clientes y 180 MB con 20.
- **Operaciones:** cada consulta a la matriz de distancias realizada por el algoritmo, contada igual en los cuatro. Se excluye el cálculo final del costo con la función compartida.
- **Estados procesados:** nodos explorados en Backtracking; estados (subconjunto, último cliente) calculados en Held-Karp; ausente en Prim + DFS y Nearest Neighbor.
- **Costo:** función común aplicada a la ruta.
- **Desviación:** comparación respecto al óptimo demostrado o a la mejor solución registrada. Se calcula en el modo de experimentación, no en el resultado individual.

No se incluirán lectura de archivos, consultas externas ni visualización dentro de la medición del tiempo algorítmico.

Cuando una métrica no esté disponible, se representará como ausente, no mediante un valor inventado.

El cálculo de desviación identificará explícitamente el tipo de referencia utilizada. No se calculará un porcentaje si la distancia de referencia es cero.

## 9. Salida y ejecución

### Contrato de salida JSON

Cada resultado contiene los campos de `Resultado` y el identificador de la instancia. La ruta usa posiciones de la lista de ubicaciones. Los campos que no corresponden valen `null`.

Ejemplo para la instancia de la sección 5 (costo redondeado; tiempo, memoria y operaciones ilustrativos):

```json
{
  "instancia": "piloto_n3_s42",
  "algoritmo": "HeldKarp",
  "estado": "Completado",
  "ruta": [0, 1, 3, 2, 0],
  "costoTotal": 30.6899,
  "metricas": {
    "tiempoMs": 0.012,
    "memoriaBytes": 512,
    "operaciones": 48,
    "estadosProcesados": 12
  },
  "mensaje": null
}
```

Con `NoAplicable`, `LimiteExcedido` o `Error`, `ruta` y `costoTotal` valen `null` y `mensaje` explica el motivo.

`metricas` vale `null` cuando el algoritmo no llegó a ejecutarse (`NoAplicable` o `LimiteExcedido`). Con `Error` después de ejecutarse, por ejemplo por una ruta inválida, las métricas medidas se conservan.

### Modos de ejecución

Un único ejecutable `routeopt` con tres modos:

- `resolver`: carga una instancia y ejecuta uno o todos los algoritmos.
- `experimento`: ejecuta las simulaciones piloto y calcula las comparaciones.
- `generar`: crea una instancia cartesiana a partir de un número de clientes y una semilla.

`resolver` y `experimento` muestran tablas en consola y exportan resultados en JSON. Los argumentos de `experimento` y `generar` se documentarán al implementarlos.

#### Modo `resolver`

```
routeopt resolver <instancia.json> [--algoritmo NOMBRE] [--salida resultados.json]
routeopt ayuda
```

- `--algoritmo`: `backtracking`, `heldkarp`, `primdfs`, `nearest` o `todos` (por defecto). Se distinguen mayúsculas y minúsculas.
- `--salida`: guarda la lista de resultados en JSON según el contrato anterior. Sin esta opción solo se muestra la consola. Crea las carpetas que falten.
- Cada opción se indica una sola vez. Las opciones desconocidas y los argumentos de más se rechazan.

En consola se muestran:

1. una tabla con estado, costo, tiempo, memoria, operaciones y estados procesados de cada algoritmo (`-` cuando el dato no existe);
2. las rutas, con los `id` de las ubicaciones;
3. los mensajes (garantía de Prim + DFS o motivo de `NoAplicable`, `LimiteExcedido` y `Error`).

Códigos de salida:

| Código | Significado |
| ------ | ----------- |
| 0 | Ejecución correcta. `NoAplicable` y `LimiteExcedido` son respuestas esperadas, no errores. |
| 1 | Archivo ilegible, JSON mal formado, instancia inválida (se listan todos sus errores), fallo al guardar o algún algoritmo con estado `Error`. |
| 2 | Argumentos incorrectos; se muestra además el modo de uso. |

En Windows la consola se cambia a UTF-8 mientras se ejecuta el programa, para mostrar bien las tildes, y se restaura al terminar.

## 10. Pruebas y experimentos

Se utilizarán ejecutables de prueba propios, sin frameworks externos, registrados en CTest. Las comprobaciones usan la mini herramienta `tests/Comprobar.h`: cada fallo indica archivo y línea, y la prueba termina con código distinto de 0.

Comprobaciones iniciales:

- Validación de matrices y datos incorrectos.
- Cálculo del costo de rutas conocidas.
- Inicio y retorno al almacén.
- Visita única a cada cliente.
- Coincidencia del costo óptimo de Backtracking y Held-Karp.
- Comportamiento de Prim + DFS según la simetría y la desigualdad triangular.
- Funcionamiento de Nearest Neighbor y desempates.

Las instancias piloto se generan una vez con una semilla controlada y se guardan como JSON en `data/instancias/piloto/`, junto con su semilla. Los experimentos leen esos archivos, de modo que los resultados no dependen del compilador.

Se generan 3 instancias por tamaño (semillas 1, 2 y 3). Cada algoritmo se ejecuta 5 veces por instancia y se reporta la mediana del tiempo; las demás métricas son deterministas.

Tamaños piloto:

| Grupo     | Clientes        | Algoritmos                          |
| --------- | --------------- | ----------------------------------- |
| Pequeñas  | 5, 7, 9 y 10    | Los cuatro                          |
| Medianas  | 12, 14, 16 y 18 | Held-Karp, Prim + DFS y Nearest Neighbor; Backtracking solo con 12 |

El experimento ejecuta los cuatro algoritmos en todas las instancias y los límites de la sección 7 deciden cuáles corren: por encima de su límite, un algoritmo queda registrado como `LimiteExcedido`. Por eso Backtracking también corre con 12 clientes, su límite.

La cantidad de instancias y repeticiones podrá ajustarse según las mediciones.

Las comparaciones oficiales utilizarán compilación Release y un entorno documentado.

## 11. Interfaz y API HTTP — Versión posterior

La aplicación final tendrá un frontend HTML, CSS y JavaScript comunicado con un servidor HTTP local desarrollado en C++.

Se utilizará una API HTTP/JSON pequeña con convenciones REST:

- `POST /api/ejecuciones`: ejecutar uno o varios algoritmos.
- `GET /api/health`: verificación opcional del servidor.
- Solicitudes independientes, sin sesiones obligatorias.
- Respuestas JSON consistentes con el contrato de salida.
- Métodos HTTP y códigos de estado apropiados.

El servidor servirá también los archivos del frontend, evitando un segundo servidor y configuraciones CORS innecesarias.

La biblioteca HTTP definitiva se seleccionará durante esa etapa. cpp-httplib es el candidato inicial.

El servidor escuchará localmente en `127.0.0.1`.

## 12. Integración geográfica — Versión posterior

Google Maps Platform se contempla para seleccionar ubicaciones, obtener distancias viales y visualizar rutas.

La optimización del orden de visitas será realizada exclusivamente por los algoritmos C++.

Las distancias viales se incorporarán como matriz importada, posiblemente asimétrica, sin modificar los algoritmos.

El sistema deberá funcionar con instancias simuladas sin depender de Internet.

## 13. Criterios para iniciar y cerrar etapas

La implementación comenzará por las estructuras, la construcción del grafo y las validaciones.

Cada módulo deberá compilar, tener responsabilidades claras y contar con pruebas relevantes antes de considerarse completado.

Para el Avance 2 deberán existir evidencias reproducibles de:

1. Carga de instancias.
2. Construcción y validación de grafos.
3. Backtracking y Held-Karp.
4. Prim + DFS y Nearest Neighbor.
5. Métricas y cálculo de costos.
6. Simulaciones piloto y resultados preliminares.

Pendiente para la etapa final: recomendación de algoritmo según el tamaño de la instancia (RF11) y exportación CSV si resulta útil para las gráficas.

Las decisiones pendientes se resolverán cuando resulten necesarias y se actualizará este documento únicamente si afectan al diseño o los contratos establecidos.
