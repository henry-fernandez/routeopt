// Página "Experimentos": carga un archivo de resultados de routeopt experimento y muestra las
// gráficas comparativas y la tabla resumen por número de clientes.

import { leerRegistros, resumenComoCsv, resumir } from "./agregacion.js";
import { descargarTexto, descargarUrl } from "./descargas.js";
import { COLOR_DE_ALGORITMO, crearGrafica, ejeDeClientesLogaritmico } from "./graficas.js";
import {
  ALGORITMOS,
  SIN_DATO,
  crearElemento,
  formatearEntero,
  formatearMemoria,
  formatearTiempo,
  nombreDeAlgoritmo,
  textoDeEstado,
} from "./resultados.js";

const TODOS = ALGORITMOS.map((algoritmo) => algoritmo.api);
const APROXIMADOS = ["PrimDfs", "NearestNeighbor"];

const formatoCompacto = new Intl.NumberFormat("en-US", { notation: "compact", maximumFractionDigits: 1 });

// Marcas de los ejes: sin decimales de relleno (0.001 ms, 1 ms, 1 s; 32 B, 1 KB, 32 MB).
function marcaDeTiempo(milisegundos) {
  return milisegundos >= 1000 ? `${milisegundos / 1000} s` : `${Number(milisegundos.toPrecision(1))} ms`;
}

function marcaDeMemoria(bytes) {
  const unidades = ["B", "KB", "MB", "GB"];
  let valor = bytes;
  let unidad = 0;
  while (valor >= 1024 && unidad + 1 < unidades.length) {
    valor /= 1024;
    unidad += 1;
  }
  return `${Math.round(valor)} ${unidades[unidad]}`;
}

// Métricas de la tabla. Las que tienen `grafica` se muestran también como gráfica.
//   valor:   número de una celda del resumen (mediana entre las instancias del mismo tamaño);
//   formato: texto de ese número en la tabla y en el recuadro de la gráfica.
// El subtítulo de cada gráfica termina con la frase sobre los ejes (textoDeEjes), que depende del
// archivo cargado.
const METRICAS = [
  {
    clave: "tiempo",
    nombre: "Tiempo",
    valor: (celda) => celda.tiempoMs,
    formato: formatearTiempo,
    grafica: {
      titulo: "Tiempo de ejecución",
      subtitulo: "Mediana entre las instancias de cada tamaño.",
      algoritmos: TODOS,
      escala: "log",
      factorMarcas: 10,
      minimo: 0.0001, // Resolución del reloj, en milisegundos.
      formatoEje: marcaDeTiempo,
    },
  },
  {
    clave: "memoria",
    nombre: "Memoria",
    valor: (celda) => celda.memoriaBytes,
    formato: formatearMemoria,
    grafica: {
      titulo: "Memoria",
      subtitulo: "Estimación de las estructuras principales de cada algoritmo, sin la matriz de distancias.",
      algoritmos: TODOS,
      escala: "log",
      factorMarcas: 32,
      minimo: 1,
      formatoEje: marcaDeMemoria,
    },
  },
  {
    clave: "operaciones",
    nombre: "Operaciones",
    valor: (celda) => celda.operaciones,
    formato: formatearEntero,
    grafica: {
      titulo: "Operaciones",
      subtitulo:
        "Consultas a la matriz de distancias. Prim + DFS y Nearest Neighbor hacen la misma cantidad, " +
        "así que sus líneas coinciden.",
      algoritmos: TODOS,
      escala: "log",
      factorMarcas: 10,
      minimo: 1,
      formatoEje: (valor) => formatoCompacto.format(valor),
    },
  },
  {
    clave: "estados",
    nombre: "Estados",
    valor: (celda) => celda.estadosProcesados,
    formato: formatearEntero,
  },
  {
    clave: "desviacion",
    nombre: "Desviación",
    valor: (celda) => celda.desviacionPct,
    formato: (valor) => `${valor.toFixed(2)} %`,
    grafica: {
      titulo: "Desviación de los algoritmos aproximados",
      subtitulo:
        "Cuánto más larga es la ruta que la referencia de su instancia: la óptima si un algoritmo exacto " +
        "terminó o, si no, la mejor encontrada. Mediana entre las instancias de cada tamaño. La línea se " +
        "corta donde cambia la referencia, porque los valores no son comparables. Los exactos no se " +
        "muestran: su desviación es 0.",
      algoritmos: APROXIMADOS,
      escala: "lineal",
      formatoEje: (valor) => `${valor} %`,
      cortarAlCambiarReferencia: true,
    },
  },
];

const TEXTO_REFERENCIA = { optimo: "Óptimo", mejorConocida: "Mejor ruta encontrada" };

const estado = {
  resumen: null,
  nombreBase: "", // Nombre del archivo cargado, sin extensión: se usa en los archivos exportados.
  metricaDeTabla: "tiempo",
  graficas: [], // Gráficas de Chart.js en pantalla; se destruyen antes de cargar otro archivo.
};

const elementos = Object.fromEntries(
  ["cargar", "archivo", "descripcion", "estado", "contenido", "graficas", "selector", "tabla", "exportar-csv"].map(
    (id) => [id, document.getElementById(id)],
  ),
);

function mostrarError(mensaje) {
  elementos.estado.textContent = mensaje ?? "";
  elementos.estado.hidden = !mensaje;
}

// Frase sobre las escalas de una gráfica. El eje vertical lo fija la métrica; el de clientes es
// logarítmico o lineal según los tamaños del archivo cargado.
function textoDeEjes(escalaVertical, clientesLogaritmico) {
  const verticalLogaritmico = escalaVertical === "log";
  if (verticalLogaritmico && clientesLogaritmico) {
    return "Los dos ejes son logarítmicos.";
  }
  if (verticalLogaritmico) {
    return "El eje vertical es logarítmico.";
  }
  return clientesLogaritmico ? "El eje de clientes es logarítmico." : "";
}

// Una tarjeta por gráfica: título, explicación, lienzo y botón para descargarla como imagen.
function dibujarGraficas() {
  for (const grafica of estado.graficas) {
    grafica.destroy();
  }
  estado.graficas = [];
  elementos.graficas.replaceChildren();
  const clientesLogaritmico = ejeDeClientesLogaritmico(estado.resumen.tamanos);

  for (const metrica of METRICAS.filter((candidata) => candidata.grafica)) {
    const tarjeta = crearElemento("article", "tarjeta");
    const marco = crearElemento("div", "lienzo-marco");
    const lienzo = document.createElement("canvas");
    lienzo.setAttribute("role", "img");
    lienzo.setAttribute("aria-label", `${metrica.grafica.titulo} según el número de clientes. Los valores están en la tabla resumen.`);
    marco.append(lienzo);
    const ejes = textoDeEjes(metrica.grafica.escala, clientesLogaritmico);
    const subtitulo = ejes ? `${metrica.grafica.subtitulo} ${ejes}` : metrica.grafica.subtitulo;
    tarjeta.append(crearElemento("h3", "", metrica.grafica.titulo), crearElemento("p", "ayuda", subtitulo), marco);
    elementos.graficas.append(tarjeta);

    const grafica = crearGrafica(lienzo, estado.resumen, {
      ...metrica.grafica,
      valor: metrica.valor,
      formatoValor: metrica.formato,
    });
    if (!grafica) {
      marco.replaceChildren(crearElemento("p", "ayuda", "El archivo no tiene datos para esta gráfica."));
      continue;
    }
    estado.graficas.push(grafica);

    const boton = crearElemento("button", "", "Descargar imagen (PNG)");
    boton.type = "button";
    boton.addEventListener("click", () =>
      descargarUrl(`grafica_${metrica.clave}_${estado.nombreBase}.png`, grafica.toBase64Image("image/png", 1)),
    );
    const botones = crearElemento("div", "botones");
    botones.append(boton);
    tarjeta.append(botones);
  }
}

// Texto de una celda de la tabla: el valor de la métrica o, si el algoritmo no se ejecutó, el motivo.
function textoDeCelda(celda, metrica) {
  if (!celda) {
    return SIN_DATO;
  }
  if (celda.completadas === 0) {
    return textoDeEstado(celda.estado);
  }
  const valor = metrica.valor(celda);
  if (valor === null) {
    return SIN_DATO;
  }
  // Si solo completó en parte de las instancias, se indica en cuántas.
  const parcial = celda.completadas < celda.instancias ? ` (${celda.completadas} de ${celda.instancias})` : "";
  return `${metrica.formato(valor)}${parcial}`;
}

function dibujarTabla() {
  const resumen = estado.resumen;
  const metrica = METRICAS.find((candidata) => candidata.clave === estado.metricaDeTabla);

  const tabla = crearElemento("table", "tabla");
  const cabecera = tabla.createTHead().insertRow();
  for (const titulo of ["Clientes", "Grupo", "Instancias"]) {
    const celda = crearElemento("th", titulo === "Grupo" ? "" : "numero", titulo);
    celda.scope = "col";
    cabecera.append(celda);
  }
  for (const api of resumen.algoritmos) {
    const celda = crearElemento("th", "numero");
    celda.scope = "col";
    // La marca de color es la misma que identifica al algoritmo en las gráficas.
    const marca = crearElemento("span", "marca-serie");
    marca.style.background = COLOR_DE_ALGORITMO[api];
    celda.append(marca, nombreDeAlgoritmo(api));
    cabecera.append(celda);
  }
  const referencia = crearElemento("th", "", "Referencia");
  referencia.scope = "col";
  cabecera.append(referencia);

  const cuerpo = tabla.createTBody();
  for (const fila of resumen.filas) {
    const filaTabla = cuerpo.insertRow();
    const clientes = crearElemento("th", "numero", String(fila.clientes));
    clientes.scope = "row";
    filaTabla.append(clientes);
    filaTabla.insertCell().textContent = fila.tramo.nombre;
    const instancias = filaTabla.insertCell();
    instancias.className = "numero";
    instancias.textContent = String(fila.instancias);

    for (const api of resumen.algoritmos) {
      const celda = filaTabla.insertCell();
      const datos = fila.celdas[api];
      celda.className = "numero";
      celda.textContent = textoDeCelda(datos, metrica);
      if (datos && datos.completadas === 0) {
        celda.classList.add("celda-sin-ejecutar");
      }
      if (fila.tramo.recomendado === api) {
        celda.classList.add("celda-recomendada");
      }
    }
    filaTabla.insertCell().textContent = TEXTO_REFERENCIA[fila.tipoReferencia] ?? SIN_DATO;
  }
  elementos.tabla.replaceChildren(tabla);
}

// Botones de opción para elegir la métrica de la tabla.
function crearSelector() {
  for (const metrica of METRICAS) {
    const etiqueta = document.createElement("label");
    const opcion = document.createElement("input");
    opcion.type = "radio";
    opcion.name = "metrica";
    opcion.value = metrica.clave;
    opcion.checked = metrica.clave === estado.metricaDeTabla;
    opcion.addEventListener("change", () => {
      estado.metricaDeTabla = metrica.clave;
      dibujarTabla();
    });
    etiqueta.append(opcion, ` ${metrica.nombre}`);
    elementos.selector.append(etiqueta);
  }
}

function describir(nombreArchivo, resumen) {
  const tamanos = resumen.tamanos;
  const rango = tamanos.length === 1 ? `${tamanos[0]} clientes` : `de ${tamanos[0]} a ${tamanos[tamanos.length - 1]} clientes`;
  const partes = [
    nombreArchivo,
    `${resumen.registros} resultados`,
    `${resumen.instancias} ${resumen.instancias === 1 ? "instancia" : "instancias"}`,
    rango,
  ];
  if (resumen.repeticiones !== null) {
    partes.push(`${resumen.repeticiones} ${resumen.repeticiones === 1 ? "medición" : "mediciones"} de tiempo por algoritmo`);
  }
  return partes.join(" · ");
}

async function cargarArchivo(archivo) {
  try {
    const resumen = resumir(leerRegistros(await archivo.text()));
    estado.resumen = resumen;
    estado.nombreBase = archivo.name.replace(/\.[^.]+$/, "");
    mostrarError(null);
    elementos.descripcion.textContent = describir(archivo.name, resumen);
    elementos.contenido.hidden = false; // Antes de dibujar: Chart.js necesita el tamaño del lienzo.
    // El lienzo no se vuelve a dibujar cuando llega la fuente: se espera a que esté cargada. Si no
    // se puede cargar, las gráficas usan la de respaldo.
    await document.fonts.load('12px "DM Sans"').catch(() => {});
    dibujarGraficas();
    dibujarTabla();
  } catch (error) {
    mostrarError(`No se pudo cargar "${archivo.name}": ${error.message}`);
  }
}

elementos.cargar.addEventListener("click", () => elementos.archivo.click());
elementos.archivo.addEventListener("change", () => {
  const archivo = elementos.archivo.files[0];
  elementos.archivo.value = ""; // Permite volver a elegir el mismo archivo.
  if (archivo) {
    cargarArchivo(archivo);
  }
});
elementos["exportar-csv"].addEventListener("click", () => {
  // El BOM inicial hace que Excel lea el archivo como UTF-8.
  descargarTexto(`resumen_${estado.nombreBase}.csv`, `﻿${resumenComoCsv(estado.resumen)}`, "text/csv");
});

crearSelector();
