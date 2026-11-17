// Resumen de los resultados de un experimento: agrupa los registros por número de clientes y
// algoritmo, y calcula la mediana de cada métrica entre las instancias del mismo tamaño.
// No toca la página: recibe y devuelve datos.

import { ALGORITMOS } from "./resultados.js";

// Tramos de tamaño de la recomendación (docs/IMPLEMENTACION.md, sección 7). Los límites deben
// coincidir con kMaxClientesPequena (src/algorithms/Recomendacion.h) y kMaxClientesHeldKarp
// (src/algorithms/Algoritmos.h).
export const TRAMOS = [
  { clave: "pequena", nombre: "Pequeñas", maxClientes: 10, recomendado: "Backtracking" },
  { clave: "mediana", nombre: "Medianas", maxClientes: 20, recomendado: "HeldKarp" },
  { clave: "grande", nombre: "Grandes", maxClientes: Infinity, recomendado: "NearestNeighbor" },
];

export function tramoDe(clientes) {
  return TRAMOS.find((tramo) => clientes <= tramo.maxClientes);
}

// Valor central de una lista no vacía; con cantidad par, el promedio de los dos centrales.
export function mediana(valores) {
  const ordenados = [...valores].sort((a, b) => a - b);
  const mitad = Math.floor(ordenados.length / 2);
  return ordenados.length % 2 === 1 ? ordenados[mitad] : (ordenados[mitad - 1] + ordenados[mitad]) / 2;
}

// Lee el texto de un archivo de resultados y devuelve su lista de registros. Lanza un Error con
// el motivo si no es la salida de un experimento.
export function leerRegistros(texto) {
  let datos;
  try {
    datos = JSON.parse(texto);
  } catch {
    throw new Error("El archivo no contiene JSON válido.");
  }
  if (!Array.isArray(datos) || datos.length === 0) {
    throw new Error("El archivo debe contener una lista de resultados.");
  }
  const conocidos = new Set(ALGORITMOS.map((algoritmo) => algoritmo.api));
  for (const registro of datos) {
    if (typeof registro !== "object" || registro === null || !conocidos.has(registro.algoritmo)) {
      throw new Error("El archivo contiene elementos que no son resultados de RouteOpt.");
    }
    if (!Number.isInteger(registro.clientes) || typeof registro.estado !== "string") {
      throw new Error(
        "Los resultados no indican el número de clientes: el archivo debe ser la salida de " +
          "routeopt experimento o de «Exportar resultados».",
      );
    }
  }
  return datos;
}

// Mediana de un campo entre los registros que lo tienen; null si ninguno lo tiene.
function medianaDe(registros, leer) {
  const valores = registros.map(leer).filter((valor) => valor !== null && valor !== undefined);
  return valores.length === 0 ? null : mediana(valores);
}

// Resume un grupo de registros del mismo tamaño y algoritmo.
function resumirGrupo(clientes, algoritmo, registros) {
  const completados = registros.filter((registro) => registro.estado === "Completado");
  const desviaciones = completados.map((registro) => registro.desviacionPct).filter((valor) => valor !== null);
  return {
    clientes,
    algoritmo,
    instancias: registros.length,
    completadas: completados.length,
    // Si ninguna instancia completó, el estado del grupo es el de sus registros (por ejemplo,
    // LimiteExcedido).
    estado: completados.length > 0 ? "Completado" : registros[0].estado,
    tiempoMs: medianaDe(completados, (registro) => registro.metricas?.tiempoMs),
    memoriaBytes: medianaDe(completados, (registro) => registro.metricas?.memoriaBytes),
    operaciones: medianaDe(completados, (registro) => registro.metricas?.operaciones),
    estadosProcesados: medianaDe(completados, (registro) => registro.metricas?.estadosProcesados),
    desviacionPct: desviaciones.length === 0 ? null : mediana(desviaciones),
    desviacionMaxPct: desviaciones.length === 0 ? null : Math.max(...desviaciones),
  };
}

// Resumen completo: los tamaños presentes, en orden, y una celda por tamaño y algoritmo.
//   tamanos:     [5, 7, 9, ...]
//   filas:       por tamaño, {clientes, tramo, instancias, tipoReferencia, celdas: {api: celda}}
//   algoritmos:  los algoritmos (nombre de la API) que aparecen en los datos, en el orden habitual
//   instancias, repeticiones: totales para describir el archivo
export function resumir(registros) {
  const porTamano = new Map();
  for (const registro of registros) {
    if (!porTamano.has(registro.clientes)) {
      porTamano.set(registro.clientes, []);
    }
    porTamano.get(registro.clientes).push(registro);
  }

  const tamanos = [...porTamano.keys()].sort((a, b) => a - b);
  const presentes = new Set(registros.map((registro) => registro.algoritmo));
  const algoritmos = ALGORITMOS.map((algoritmo) => algoritmo.api).filter((api) => presentes.has(api));

  const filas = tamanos.map((clientes) => {
    const delTamano = porTamano.get(clientes);
    const celdas = {};
    for (const api of algoritmos) {
      const grupo = delTamano.filter((registro) => registro.algoritmo === api);
      if (grupo.length > 0) {
        celdas[api] = resumirGrupo(clientes, api, grupo);
      }
    }
    return {
      clientes,
      tramo: tramoDe(clientes),
      instancias: new Set(delTamano.map((registro) => registro.instancia)).size,
      tipoReferencia: delTamano.find((registro) => registro.tipoReferencia)?.tipoReferencia ?? null,
      celdas,
    };
  });

  const repeticiones = registros.map((registro) => registro.repeticiones).filter((valor) => valor > 0);
  return {
    tamanos,
    filas,
    algoritmos,
    registros: registros.length,
    instancias: new Set(registros.map((registro) => registro.instancia)).size,
    repeticiones: repeticiones.length === 0 ? null : Math.max(...repeticiones),
  };
}

// Texto CSV del resumen, con una línea por tamaño y algoritmo. Usa coma como separador y punto
// decimal; los campos sin dato quedan vacíos.
export function resumenComoCsv(resumen) {
  const encabezado = [
    "clientes", "tramo", "algoritmo", "instancias", "completadas", "estado", "tiempo_ms_mediana",
    "memoria_bytes_mediana", "operaciones_mediana", "estados_procesados_mediana",
    "desviacion_pct_mediana", "desviacion_pct_maxima", "tipo_referencia", "recomendado",
  ];
  const lineas = [encabezado.join(",")];
  for (const fila of resumen.filas) {
    for (const api of resumen.algoritmos) {
      const celda = fila.celdas[api];
      if (!celda) {
        continue;
      }
      const campos = [
        fila.clientes, fila.tramo.clave, api, celda.instancias, celda.completadas, celda.estado,
        celda.tiempoMs, celda.memoriaBytes, celda.operaciones, celda.estadosProcesados,
        celda.desviacionPct, celda.desviacionMaxPct, fila.tipoReferencia,
        fila.tramo.recomendado === api ? "si" : "no",
      ];
      lineas.push(campos.map((campo) => (campo === null || campo === undefined ? "" : String(campo))).join(","));
    }
  }
  return `${lineas.join("\r\n")}\r\n`;
}
