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
| Recomendación de algoritmo según el tamaño (etapa final) | Implementado y probado |
| Distancias en línea recta entre coordenadas geográficas (etapa final) | Implementado y probado |

La interfaz web y la integración geográfica se incorporarán en una versión posterior.

## Instalación

El entorno de referencia es Windows 10 u 11 con MSYS2, que aporta el compilador g++, CMake y Ninja. Las versiones probadas son g++ 16.2, CMake 4.4 y Ninja 1.13; también sirven versiones más recientes (CMake debe ser 3.21 o superior).

Si solo necesitas ejecutar el programa ya compilado, pasa a [Usar el ejecutable sin compilar](#usar-el-ejecutable-sin-compilar).

### 1. Instalar MSYS2

1. Descargar el instalador desde [msys2.org](https://www.msys2.org) y ejecutarlo con las opciones por defecto (se instala en `C:\msys64`).
2. Al terminar, abrir la terminal **MSYS2 UCRT64** desde el menú Inicio.

### 2. Instalar el compilador, CMake y Ninja

En la terminal MSYS2 UCRT64, primero actualizar MSYS2:

```
pacman -Syu
```

Si la terminal se cierra durante la actualización, volver a abrirla y repetir `pacman -Syu`. Después, instalar las herramientas:

```
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja
```

### 3. Agregar las herramientas al PATH

Para usarlas desde PowerShell, el símbolo del sistema o VS Code:

1. Buscar «Editar las variables de entorno» en el menú Inicio y abrir **Variables de entorno**.
2. En las variables de usuario, seleccionar `Path`, pulsar **Editar**, luego **Nuevo**, y escribir `C:\msys64\ucrt64\bin`.
3. Aceptar y **cerrar y volver a abrir** las terminales y VS Code para que tomen el cambio.

### 4. Comprobar la instalación

En una terminal nueva (PowerShell o símbolo del sistema):

```
g++ --version
cmake --version
ninja --version
```

Cada comando debe mostrar su versión. Si alguno responde que no se reconoce, revisar el paso 3.

### 5. Obtener el código

Descomprimir `Programa.rar` y abrir una terminal en la carpeta raíz: la que contiene `CMakeLists.txt`. Todos los comandos que siguen se ejecutan desde ahí.

## Compilación y pruebas

### Desde la terminal

```
cmake --preset release
cmake --build --preset release
ctest --preset release
```

1. El primer comando configura el proyecto en `build/`: compilación Release con Ninja.
2. El segundo compila el programa `routeopt` y las pruebas.
3. El tercero ejecuta las 10 pruebas. Al final debe aparecer `100% tests passed out of 10`.

Todo lo generado queda en `build/`, incluido `build\routeopt.exe`. Para compilar desde cero basta con borrar esa carpeta.

### Desde Visual Studio Code

1. Instalar las extensiones **C/C++** y **CMake Tools**, ambas de Microsoft.
2. Abrir la carpeta raíz del proyecto con **Archivo → Abrir carpeta**.
3. Cuando CMake Tools pregunte por el preset, elegir **Release (MSYS2 UCRT64 + Ninja)**. Si no pregunta, abrir la paleta de comandos (`Ctrl+Shift+P`) y ejecutar **CMake: Select Configure Preset**.
4. Compilar con el botón **Build** de la barra inferior (o `F7`) y ejecutar las pruebas con **CMake: Run Tests** desde la paleta de comandos.

## Uso

`routeopt` tiene tres modos. Los ejemplos se escriben en PowerShell o en el símbolo del sistema, desde la raíz del proyecto.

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

La recomendación depende del número de clientes: Backtracking hasta 10, Held-Karp de 11 a 20 y Nearest Neighbor con más de 20.

Opciones:

- `--algoritmo backtracking`, `heldkarp`, `primdfs`, `nearest`, `recomendado` o `todos` (por defecto, todos). `recomendado` ejecuta solo el algoritmo sugerido.
- `--salida resultados\ejemplo_n3.json` guarda los resultados en JSON.

Otras instancias incluidas:

- `data\instancias\asimetrica_n4.json` tiene distancias asimétricas (ir de A a B no cuesta lo mismo que volver): ahí Prim + DFS responde `NoAplicable`, porque necesita distancias simétricas.
- `data\instancias\reales\ejemplo_lima_n5.json` usa coordenadas geográficas reales (longitud y latitud): las distancias se calculan en línea recta sobre la superficie terrestre, en metros.

### Generar una instancia

```
build\routeopt generar --clientes 10 --semilla 4 --salida build\prueba_n10.json
```

Crea un almacén y 10 clientes con coordenadas al azar. La misma semilla produce siempre el mismo archivo, y el `id` de la instancia es el nombre del archivo (`prueba_n10`). En este ejemplo se guarda dentro de `build/`, la carpeta de compilación.

### Ejecutar un experimento

```
build\routeopt experimento data\instancias\piloto --salida resultados\piloto.json
```

Ejecuta los cuatro algoritmos sobre las 24 instancias piloto, mide cada uno 5 veces (`--repeticiones` cambia ese número) y muestra una tabla con la desviación de cada ruta respecto del óptimo. Tarda unos segundos.

Esta corrida reemplaza `resultados\piloto.json`; al repetirla solo cambian los tiempos. Los resultados no deben guardarse dentro de la carpeta de instancias, porque el siguiente experimento intentaría cargarlos como una instancia más.

### Ayuda y códigos de salida

`build\routeopt ayuda` muestra el modo de uso. El programa termina con código 0 si todo salió bien, 1 si hubo un problema con los archivos o los datos, y 2 si los argumentos son incorrectos (en ese caso también muestra el modo de uso).

El formato de las instancias, la salida JSON y todas las reglas de cada modo están en `docs/IMPLEMENTACION.md`, secciones 5, 9 y 10.

## Usar el ejecutable sin compilar

`build\routeopt.exe` está enlazado de forma estática: funciona en Windows 10 u 11 sin instalar MSYS2. Para usarlo en otra computadora basta con copiarlo junto con la carpeta `data/`, manteniendo la misma organización de carpetas para que funcionen las rutas de los ejemplos.

## Problemas frecuentes

| Síntoma | Causa y solución |
| --- | --- |
| `'cmake' no se reconoce como un comando…` (o `g++`, o `ninja`) | Falta `C:\msys64\ucrt64\bin` en el `PATH` (Instalación, paso 3), o la terminal se abrió antes de agregarlo: cerrarla y abrir una nueva. |
| CMake no puede leer `CMakePresets.json` (`Could not read presets`) | La versión de CMake es anterior a 3.21. Actualizarla con `pacman -Syu` en la terminal MSYS2 UCRT64. |
| `Does not match the generator used previously` | La carpeta `build/` se creó con otro generador o desde otro IDE. Borrar `build/` y volver a ejecutar `cmake --preset release`. |
| CMake usa otro compilador (por ejemplo, el de otra instalación de MinGW) | `where.exe g++` muestra el orden en que se encuentran: `C:\msys64\ucrt64\bin` debe aparecer primero en el `PATH`. Después, borrar `build/` y volver a configurar. |
| `Error: No se pudo abrir el archivo '...'` | Las rutas de los ejemplos son relativas a la carpeta desde donde se ejecuta el programa: abrir la terminal en la raíz del proyecto. |
| `Error: No se pudo cargar '...'` en un experimento | La carpeta contiene un archivo `.json` que no es una instancia, por ejemplo resultados guardados ahí. Moverlo a otra carpeta. |

## Documentación

Consultar `docs/IMPLEMENTACION.md` para conocer las decisiones técnicas, los formatos de datos y los criterios de implementación.
