# RouteOpt

Sistema de optimización de rutas de distribución desarrollado para el curso de Análisis y Diseño de Algoritmos.

El problema es una variante del Problema del Viajante (TSP): un vehículo parte de un almacén, visita cada cliente exactamente una vez y regresa al origen, minimizando la distancia total. RouteOpt lo resuelve y compara cuatro algoritmos, implementados directamente en C++, sin bibliotecas ni servicios externos de optimización:

- **Backtracking:** solución exacta mediante exploración sistemática.
- **Held-Karp:** solución exacta mediante programación dinámica.
- **Prim + DFS:** aproximación basada en un árbol de expansión mínima.
- **Nearest Neighbor:** heurística voraz del vecino más cercano.

El motor está escrito en C++17, con CMake y CTest, y guarda instancias y resultados en JSON. Un servidor HTTP local en C++ entrega la interfaz web (HTML, CSS y JavaScript), con el mapa de Google Maps y gráficas de Chart.js. Es un monolito modular: el motor algorítmico no depende de la interfaz web ni de los servicios geográficos.

## Estado

La etapa final está completa:

- Ejecutable `routeopt` con los modos `resolver`, `experimento`, `generar` y `servidor`: los cuatro algoritmos, la recomendación según el número de clientes y las distancias en línea recta entre coordenadas geográficas.
- Servidor HTTP local, API e interfaz web con Google Maps y gráficas de los experimentos.
- Experimentos con sus resultados: piloto (24 instancias), final (42 instancias de 5 a 1000 clientes) y reales (4 instancias de Lima y Callao).

El motor, la línea de comandos, el servidor y la API tienen 12 pruebas automáticas. La interfaz web se verificó a mano en el navegador.

## Ejecución

`03 Programa.rar` contiene la carpeta `RouteOpt`, con el código, los datos, los resultados, la interfaz web y el ejecutable ya compilado (`build\routeopt.exe`). Ese ejecutable está enlazado de forma estática: funciona en Windows 10 u 11 sin instalar MSYS2. Si se parte del repositorio, primero hay que [compilar el proyecto](#compilación).

Abrir una terminal (PowerShell o símbolo del sistema) en la carpeta `RouteOpt`, o en la raíz del repositorio: la que contiene `CMakeLists.txt`. Los comandos de esta sección se ejecutan desde ahí, porque las rutas de los ejemplos son relativas a esa carpeta. Si se copia el ejecutable a otro lugar, hay que copiar también `data\`, `web\` y `resultados\`, con la misma organización.

### Interfaz web

La interfaz muestra un mapa de Google para elegir el almacén y los clientes, y compara los algoritmos sobre esos puntos. Necesita conexión a Internet y una clave de Google Maps Platform.

**1. Configurar la clave (una sola vez).** La copia entregada ya trae `web\config.js` con la clave, así que este paso se omite. Si se parte del repositorio, crear ese archivo a partir de la plantilla `web\config.ejemplo.js` y reemplazar `PEGAR_AQUI_LA_CLAVE` por la clave. `web\config.js` no se sube al repositorio.

```
copy web\config.ejemplo.js web\config.js
```

**2. Iniciar el servidor.**

```
build\routeopt servidor
```

Muestra dónde escucha y queda en ejecución hasta que se detiene con Ctrl+C:

```
RouteOpt en http://127.0.0.1:8080 (interfaz: carpeta 'web')
Ctrl+C para detener el servidor.
```

Solo acepta conexiones de la misma computadora. `--puerto 9000` usa otro puerto (por defecto, 8080) y `--web carpeta`, otra carpeta de interfaz (por defecto, `web`).

**3. Abrir `http://127.0.0.1:8080` en el navegador.**

- Hacer clic en el mapa para colocar el almacén y luego los clientes. Los marcadores se pueden arrastrar, y cada ubicación se puede renombrar o eliminar desde la lista.
- «Agregar al azar» coloca la cantidad indicada de clientes en la zona visible del mapa, para probar instancias medianas y grandes.
- «Resolver» ejecuta los algoritmos marcados y muestra la recomendación, la tabla comparativa y la ruta sobre el mapa. Al elegir otra fila de la tabla se muestra la ruta de ese algoritmo.
- «Guardar» descarga la instancia como JSON; ese archivo también sirve para `routeopt resolver`. «Cargar…» abre una instancia guardada, por ejemplo `data\instancias\reales\ejemplo_lima_n5.json`.
- «Exportar resultados (JSON)» descarga los resultados mostrados.

Las distancias son en línea recta entre los puntos, no por calles, y la ruta se dibuja con segmentos rectos.

### Gráficas de los experimentos

Con el servidor en marcha, el enlace «Experimentos» de la cabecera abre `http://127.0.0.1:8080/experimentos.html`. Esta página no necesita Internet ni la clave de Google Maps.

1. «Cargar resultados…» abre un archivo de resultados, por ejemplo `resultados\final.json`. También sirven `resultados\reales.json`, `resultados\piloto.json` y los archivos de «Exportar resultados (JSON)».
2. La página muestra cuatro gráficas según el número de clientes: tiempo, memoria, operaciones y desviación de los algoritmos aproximados. Cada punto es la mediana entre las instancias de ese tamaño; al pasar el puntero se ven los valores.
3. Debajo, la tabla resumen muestra la métrica elegida y resalta el algoritmo recomendado para cada grupo de tamaños.
4. «Descargar imagen (PNG)» guarda una gráfica para el informe, y «Exportar todas las métricas (CSV)» guarda la tabla completa.

### Resolver una instancia

```
build\routeopt resolver data\instancias\ejemplo_n3.json
```

Ejecuta los cuatro algoritmos sobre la instancia y muestra (los tiempos cambian en cada ejecución):

```
Instancia: ejemplo_n3 (3 clientes, distancias en unidades)

Algoritmo        Estado        Costo  Tiempo (ms)  Memoria  Operaciones  Estados
--------------------------------------------------------------------------------
Backtracking     Completado  30.6899       0.0024     40 B           21       16
HeldKarp         Completado  30.6899       0.0022    236 B           18       12
PrimDfs          Completado  30.6899       0.0029    208 B            6        -
NearestNeighbor  Completado  30.6899       0.0005     24 B            6        -

Rutas:
  Backtracking: ALM -> C1 -> C3 -> C2 -> ALM
  HeldKarp: ALM -> C2 -> C3 -> C1 -> ALM
  PrimDfs: ALM -> C2 -> C3 -> C1 -> ALM
  NearestNeighbor: ALM -> C2 -> C3 -> C1 -> ALM

Mensajes:
  PrimDfs: Se cumple la desigualdad triangular: el costo es como máximo 2 veces el óptimo

Recomendación:
  Backtracking: Instancia pequeña (hasta 10 clientes): obtiene la ruta óptima en milisegundos con memoria mínima
```

La recomendación depende solo del número de clientes: Backtracking hasta 10, Held-Karp de 11 a 20 y Nearest Neighbor con más de 20.

- `--algoritmo backtracking`, `heldkarp`, `primdfs`, `nearest`, `recomendado` o `todos` (por defecto, todos). `recomendado` ejecuta solo el algoritmo sugerido.
- `--salida resultados\ejemplo_n3.json` guarda los resultados en JSON.

Otras instancias de ejemplo:

- `data\instancias\asimetrica_n4.json` tiene distancias asimétricas (ir de A a B no cuesta lo mismo que volver). Ahí Prim + DFS responde `NoAplicable`, porque necesita distancias simétricas.
- `data\instancias\reales\ejemplo_lima_n5.json` usa coordenadas geográficas (longitud y latitud). Las distancias se calculan en línea recta sobre la superficie terrestre, en metros.

### Generar una instancia

```
build\routeopt generar --clientes 10 --semilla 4 --salida build\prueba_n10.json
```

Crea un almacén y 10 clientes con coordenadas al azar, y en este ejemplo lo guarda en `build/`. La misma semilla produce siempre el mismo archivo, y el `id` de la instancia es el nombre del archivo (`prueba_n10`).

### Ejecutar un experimento

```
build\routeopt experimento data\instancias\piloto --salida resultados\piloto.json
build\routeopt experimento data\instancias\final --salida resultados\final.json
build\routeopt experimento data\instancias\reales --salida resultados\reales.json
```

Cada comando ejecuta los cuatro algoritmos sobre todas las instancias de la carpeta y mide 5 veces el tiempo de cada uno (`--repeticiones` cambia ese número). Muestra una tabla con la desviación de cada ruta respecto de una referencia: el óptimo, si Backtracking o Held-Karp terminó, o la mejor ruta encontrada.

- `data\instancias\piloto`: 24 instancias de 5 a 18 clientes. Tarda unos segundos.
- `data\instancias\final`: 42 instancias generadas, de 5 a 1000 clientes. Tarda alrededor de medio minuto. Con más de 12 clientes Backtracking aparece como `LimiteExcedido`, y con más de 20 también Held-Karp; solo en este último caso la referencia es la mejor ruta encontrada, porque ningún algoritmo exacto terminó.
- `data\instancias\reales`: 4 instancias con coordenadas de distritos de Lima y Callao.

Cada corrida reemplaza su archivo en `resultados\`; al repetirla solo cambian los tiempos. Los resultados no deben guardarse dentro de la carpeta de instancias, porque el siguiente experimento intentaría cargarlos como una instancia más.

### Ayuda y códigos de salida

`build\routeopt ayuda` muestra el modo de uso. El programa termina con código 0 si todo salió bien, 1 si hubo un error al ejecutar (por ejemplo, un archivo ilegible o una instancia inválida) y 2 si los argumentos son incorrectos; en este último caso también muestra el modo de uso.

## Compilación

Solo hace falta compilar si se parte del repositorio o se modifica el código. Compilar reemplaza `build\routeopt.exe` por uno nuevo.

El entorno de referencia es Windows 10 u 11 con MSYS2, que aporta el compilador g++, CMake y Ninja. Las versiones probadas son g++ 16.2, CMake 4.4 y Ninja 1.13; también sirven versiones más recientes (CMake debe ser 3.21 o superior).

### 1. Instalar MSYS2 y las herramientas

1. Descargar el instalador desde [msys2.org](https://www.msys2.org) y ejecutarlo con las opciones por defecto (se instala en `C:\msys64`).
2. Abrir la terminal **MSYS2 UCRT64** desde el menú Inicio y actualizar MSYS2. Si la terminal se cierra durante la actualización, volver a abrirla y repetir el comando.

   ```
   pacman -Syu
   ```

3. Instalar el compilador, CMake y Ninja:

   ```
   pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja
   ```

### 2. Agregar las herramientas al PATH

Para usarlas desde PowerShell, el símbolo del sistema o VS Code:

1. Buscar «Editar las variables de entorno» en el menú Inicio y abrir **Variables de entorno**.
2. En las variables de usuario, seleccionar `Path`, pulsar **Editar**, luego **Nuevo**, y escribir `C:\msys64\ucrt64\bin`.
3. Aceptar y **cerrar y volver a abrir** las terminales y VS Code para que tomen el cambio.

En una terminal nueva, cada uno de estos comandos debe mostrar su versión. Si alguno no se reconoce, revisar este paso.

```
g++ --version
cmake --version
ninja --version
```

### 3. Compilar y ejecutar las pruebas

Desde la carpeta raíz del proyecto, la que contiene `CMakeLists.txt`:

```
cmake --preset release
cmake --build --preset release
ctest --preset release
```

1. El primer comando configura el proyecto en `build/`: compilación Release con Ninja.
2. El segundo compila el programa `routeopt` y las pruebas. La primera vez tarda alrededor de un minuto: los dos archivos que usan la biblioteca del servidor HTTP toman unos 20 segundos cada uno.
3. El tercero ejecuta las 12 pruebas. Al final debe aparecer `100% tests passed out of 12`.

Todo lo generado queda en `build/`, incluido `build\routeopt.exe`. Para compilar desde cero basta con borrar esa carpeta.

### Desde Visual Studio Code

1. Instalar las extensiones **C/C++** y **CMake Tools**, ambas de Microsoft.
2. Abrir la carpeta raíz del proyecto con **Archivo → Abrir carpeta**.
3. Cuando CMake Tools pregunte por el preset, elegir **Release (MSYS2 UCRT64 + Ninja)**. Si no pregunta, abrir la paleta de comandos (`Ctrl+Shift+P`) y ejecutar **CMake: Select Configure Preset**.
4. Compilar con el botón **Build** de la barra inferior (o `F7`) y ejecutar las pruebas con **CMake: Run Tests** desde la paleta de comandos.

## Problemas frecuentes

| Síntoma | Causa y solución |
| --- | --- |
| `Error: No se pudo abrir el archivo '...'` | Las rutas de los ejemplos son relativas a la carpeta desde donde se ejecuta el programa: abrir la terminal en la raíz del proyecto. |
| `Error: No se pudo cargar '...'` en un experimento | La carpeta contiene un archivo `.json` que no es una instancia, por ejemplo resultados guardados ahí. Moverlo a otra carpeta. |
| `Error: No se pudo abrir el puerto 8080 ...` | Otro programa, u otro `routeopt servidor` ya abierto, usa ese puerto. Cerrarlo o elegir otro con `--puerto`. |
| `Error: La carpeta de la interfaz 'web' no existe` | El servidor busca `web/` en la carpeta desde donde se ejecuta: abrir la terminal en la raíz del proyecto o indicar la carpeta con `--web`. |
| La página muestra «Falta la clave de Google Maps» | No existe `web\config.js` o conserva el texto de ejemplo. Crearlo como indica [Interfaz web](#interfaz-web), paso 1, y volver a cargar la página. |
| La página muestra «Google rechazó la clave de la API» | La clave de `web\config.js` no es válida o no admite Maps JavaScript API. |
| La página muestra «No se pudo cargar Google Maps» | No hay conexión a Internet. Sin mapa todavía se puede cargar una instancia desde un archivo y resolverla. |
| La página muestra «No se pudo conectar con el servidor de RouteOpt» | El servidor se detuvo: volver a ejecutar `build\routeopt servidor`. |
| La página de experimentos muestra «No se pudo cargar …» | El archivo no es una salida de `routeopt experimento` ni de «Exportar resultados (JSON)», por ejemplo una instancia. Elegir un archivo de `resultados\`. |
| Excel muestra el CSV en una sola columna | La configuración regional de Excel usa otro separador. Abrir el archivo con Datos → Desde texto/CSV y elegir la coma como delimitador. |
| `'cmake' no se reconoce como un comando…` (o `g++`, o `ninja`) | Falta `C:\msys64\ucrt64\bin` en el `PATH` ([Compilación](#compilación), paso 2), o la terminal se abrió antes de agregarlo: cerrarla y abrir una nueva. |
| CMake no puede leer `CMakePresets.json` (`Could not read presets`) | La versión de CMake es anterior a 3.21. Actualizarla con `pacman -Syu` en la terminal MSYS2 UCRT64. |
| `Does not match the generator used previously` | La carpeta `build/` se creó con otro generador o desde otro IDE. Borrar `build/` y volver a ejecutar `cmake --preset release`. |
| CMake usa otro compilador (por ejemplo, el de otra instalación de MinGW) | `where.exe g++` muestra el orden en que se encuentran: `C:\msys64\ucrt64\bin` debe aparecer primero en el `PATH`. Después, borrar `build/` y volver a configurar. |

## Documentación

`docs/IMPLEMENTACION.md` reúne los contratos y las decisiones técnicas: formato de las instancias (sección 5), algoritmos y recomendación (7), métricas (8), salida JSON, reglas de cada modo y códigos de salida (9), pruebas y experimentos (10), interfaz web y API HTTP (11) y configuración de Google Maps (12).
