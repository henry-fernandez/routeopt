# RouteOpt — Instrucciones para agentes

## 1. Contexto del proyecto

RouteOpt es un sistema de optimización de rutas de distribución desarrollado para el curso de Análisis y Diseño de Algoritmos.

- Consultar `README.md` para conocer el propósito y el estado general del proyecto.
- Consultar `docs/IMPLEMENTACION.md` para los contratos, restricciones y decisiones técnicas.
- Respetar el alcance de la etapa actual y de la tarea solicitada.
- No asumir que las funcionalidades previstas ya están implementadas.

## 2. Flujo de trabajo

### Antes de implementar

- Revisar los archivos y la documentación relevantes para la tarea.
- Identificar el objetivo, alcance y criterios de aceptación.
- Para cambios complejos, arquitectónicos o ambiguos, presentar un plan breve y solicitar aprobación antes de modificar archivos.
- Para cambios pequeños y claramente definidos, proceder sin solicitar aprobación adicional.
- No implementar funcionalidades fuera del alcance solicitado.

### Durante la implementación

- Realizar cambios pequeños, coherentes y verificables.
- Priorizar soluciones correctas, legibles y fáciles de explicar.
- Evitar sobreingeniería, abstracciones innecesarias y dependencias injustificadas.
- Respetar los contratos establecidos en `docs/IMPLEMENTACION.md`.
- Solicitar aprobación antes de modificar decisiones arquitectónicas, contratos de datos o enfoques algorítmicos acordados.
- Ante contradicciones o ambigüedades importantes, informar el problema antes de tomar decisiones que alteren el diseño.

### Después de implementar

- Compilar el código y ejecutar las pruebas correspondientes cuando sea posible.
- Informar los cambios realizados, las verificaciones ejecutadas y sus resultados.
- Comunicar errores, limitaciones y tareas pendientes.
- Actualizar la documentación únicamente cuando existan cambios relevantes.
- No continuar automáticamente con otras tareas.

## 3. Reglas técnicas

- Utilizar C++17 y la biblioteca estándar (STL).
- Utilizar CMake para la construcción y CTest para ejecutar las pruebas.
- Implementar directamente Backtracking, Held-Karp, Prim + DFS y Nearest Neighbor.
- No delegar la resolución del TSP a bibliotecas o servicios externos.
- Mantener una arquitectura monolítica modular.
- Separar el modelo de datos, los algoritmos, la entrada/salida y la experimentación.
- Mantener el motor algorítmico independiente del frontend y de los servicios geográficos.
- Utilizar JSON según los contratos establecidos en `docs/IMPLEMENTACION.md`.
- Centralizar la validación de rutas y el cálculo de costos.
- No introducir bases de datos, frameworks o dependencias adicionales sin aprobación.
- No incorporar rutas absolutas ni configuraciones personales en archivos compartidos.

## 4. Calidad y pruebas

- Incorporar pruebas reproducibles para las funcionalidades implementadas.
- Comprobar la validez y el costo de las rutas obtenidas.
- Respetar las condiciones de aplicabilidad de cada algoritmo.
- Verificar la coincidencia de Backtracking y Held-Karp cuando ambos completen la ejecución.
- Utilizar resultados deterministas cuando existan reglas de desempate definidas.
- No eliminar pruebas existentes para ocultar errores.
- No presentar resultados, métricas o funcionalidades como verificados si no lo están.
- Si no es posible ejecutar una verificación, explicar el motivo.

## 5. Documentación y mantenimiento del contexto

- Mantener `README.md` actualizado cuando cambien funcionalidades, instrucciones de uso o hitos relevantes.
- Mantener `docs/IMPLEMENTACION.md` como referencia de los contratos y decisiones técnicas vigentes.
- Actualizar los archivos de contexto cuando se aprueben nuevas decisiones o modificaciones relevantes.
- Reemplazar o eliminar información obsoleta, incorrecta o redundante.
- Consolidar información cuando la documentación crezca innecesariamente.
- Evitar duplicar información entre documentos.
- No crear nuevos archivos de contexto sin una necesidad concreta.
- Ante contradicciones entre documentación y código, informar el problema antes de modificar contratos aprobados.

## 6. Control de cambios

- Modificar únicamente los archivos necesarios para la tarea.
- Evitar refactorizaciones no solicitadas que no sean necesarias para completar el trabajo.
- No crear commits ni realizar operaciones `push` sin autorización explícita.
- Al finalizar, resumir qué se modificó, qué se comprobó y qué queda pendiente.