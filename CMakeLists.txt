cmake_minimum_required(VERSION 3.16)

project(RouteOpt LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Compilación Release por defecto: las mediciones oficiales se hacen en Release.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Tipo de compilación" FORCE)
endif()

if(MSVC)
    add_compile_options(/W4 /utf-8)
else()
    add_compile_options(-Wall -Wextra -pedantic)
endif()

# Enlace estático con MinGW (MSYS2): la biblioteca estándar de C++ se copia dentro del .exe,
# así el programa funciona en computadoras sin MSYS2 instalado.
if(MINGW)
    add_link_options(-static)
endif()

# Biblioteca con todo el motor: modelo, algoritmos, entrada/salida y experimentos.
add_library(routeopt_lib STATIC
    src/core/Numerico.cpp
    src/core/Grafo.cpp
    src/core/Validacion.cpp
    src/io/Archivos.cpp
    src/io/JsonInstancia.cpp
    src/io/JsonResultado.cpp
    src/algorithms/Backtracking.cpp
    src/algorithms/HeldKarp.cpp
    src/algorithms/PrimDfs.cpp
    src/algorithms/NearestNeighbor.cpp
    src/algorithms/Ejecucion.cpp
    src/algorithms/Recomendacion.cpp
    src/experiments/Generador.cpp
    src/experiments/Experimento.cpp
    src/api/Api.cpp
    src/api/Servidor.cpp
    src/cli/LineaDeComandos.cpp
)
target_include_directories(routeopt_lib PUBLIC src)
# nlohmann/json y cpp-httplib se marcan como SYSTEM para no mezclar sus avisos con los nuestros.
target_include_directories(routeopt_lib SYSTEM PUBLIC external)

# El servidor HTTP (cpp-httplib) atiende las solicitudes en varios hilos y, en Windows, usa la
# biblioteca de sockets del sistema.
find_package(Threads REQUIRED)
target_link_libraries(routeopt_lib PUBLIC Threads::Threads)
if(WIN32)
    target_link_libraries(routeopt_lib PUBLIC ws2_32)
endif()

# Programa de línea de comandos.
add_executable(routeopt src/main.cpp)
target_link_libraries(routeopt PRIVATE routeopt_lib)

# Pruebas: cada archivo tests/<nombre>.cpp es un ejecutable registrado en CTest.
enable_testing()

function(agregar_prueba nombre)
    add_executable(${nombre} tests/${nombre}.cpp)
    target_link_libraries(${nombre} PRIVATE routeopt_lib)
    # Carpeta raíz del proyecto, para que las pruebas encuentren data/instancias/, y carpeta de
    # compilación, donde las pruebas escriben sus archivos temporales.
    target_compile_definitions(${nombre} PRIVATE
        ROUTEOPT_DIR_FUENTE="${PROJECT_SOURCE_DIR}"
        ROUTEOPT_DIR_COMPILACION="${CMAKE_CURRENT_BINARY_DIR}")
    add_test(NAME ${nombre} COMMAND ${nombre})
endfunction()

agregar_prueba(test_numerico)
agregar_prueba(test_validacion)
agregar_prueba(test_json)
agregar_prueba(test_exactos)
agregar_prueba(test_aproximados)
agregar_prueba(test_recomendacion)
agregar_prueba(test_experimentos)
agregar_prueba(test_cli)
agregar_prueba(test_api)
agregar_prueba(test_servidor)
# test_servidor abre un puerto local: si algo quedara esperando, la prueba falla en lugar de colgarse.
set_tests_properties(test_servidor PROPERTIES TIMEOUT 60)

# Pruebas del ejecutable real (pasan según el código de salida).
add_test(NAME routeopt_resolver
         COMMAND routeopt resolver "${PROJECT_SOURCE_DIR}/data/instancias/ejemplo_n3.json")
add_test(NAME routeopt_sin_argumentos COMMAND routeopt)
set_tests_properties(routeopt_sin_argumentos PROPERTIES WILL_FAIL TRUE)
