// Gráficas de la página "Experimentos": una línea por algoritmo, según el número de clientes.
// Se dibujan con Chart.js (web/vendor/chart.umd.min.js), que queda disponible como `Chart`.

import { TRAMOS, tramoDe } from "./agregacion.js";
import { nombreDeAlgoritmo, textoDeEstado } from "./resultados.js";

// Un color fijo por algoritmo, igual en todas las gráficas: el color identifica al algoritmo
// aunque una gráfica muestre solo algunos. Los cuatro, en este orden, se distinguen también con
// las formas más comunes de daltonismo. El verde y el amarillo contrastan poco con el fondo
// blanco; por eso cada línea lleva además su nombre y la página incluye la tabla con los valores.
export const COLOR_DE_ALGORITMO = {
  Backtracking: "#2a78d6",
  HeldKarp: "#eb6834",
  PrimDfs: "#1baf7a",
  NearestNeighbor: "#eda100",
};

const SUPERFICIE = "#ffffff";
const TINTA = "#1f2933";
// Texto secundario (ejes y tramos): 5.9:1 sobre blanco, como --texto-suave en la hoja de estilos.
const TINTA_SUAVE = "#5b6672";
const CUADRICULA = "#e6e9ee";
const EJE = "#c3c9d1";
// La misma tipografía que la página (DM Sans, definida en estilos.css), con el mismo respaldo.
const FUENTE = '"DM Sans", system-ui, -apple-system, "Segoe UI", Roboto, sans-serif';
const TAMANO_TEXTO = 12;
const ALTO_LINEA = 14;

// Con una relación de 10 o más entre el tamaño mayor y el menor, el eje de clientes es logarítmico.
const RELACION_PARA_EJE_LOGARITMICO = 10;

// Indica si el eje de clientes es logarítmico para estos tamaños (ordenados de menor a mayor).
export function ejeDeClientesLogaritmico(tamanos) {
  return tamanos[tamanos.length - 1] / tamanos[0] >= RELACION_PARA_EJE_LOGARITMICO;
}

// Potencias de `factor` que cubren el intervalo [minimo, maximo], para un eje logarítmico.
function marcasPorPotencias(minimo, maximo, factor) {
  let exponente = Math.floor(Math.log(minimo) / Math.log(factor) + 1e-9);
  const marcas = [factor ** exponente];
  while (marcas[marcas.length - 1] < maximo * (1 - 1e-9)) {
    exponente += 1;
    marcas.push(factor ** exponente);
  }
  return marcas;
}

// Marcas 1, 2 y 5 de cada década dentro de [minimo, maximo] (5, 10, 20, 50, 100…).
function marcasUnoDosCinco(minimo, maximo) {
  const marcas = [];
  for (let decada = 10 ** Math.floor(Math.log10(minimo)); decada <= maximo; decada *= 10) {
    for (const multiplo of [1, 2, 5]) {
      const valor = multiplo * decada;
      if (valor >= minimo && valor <= maximo) {
        marcas.push(valor);
      }
    }
  }
  return marcas;
}

// Eje horizontal: número de clientes. Deja un margen a cada lado para que los puntos de los
// extremos no queden cortados.
function ejeDeClientes(tamanos) {
  const minimo = tamanos[0];
  const maximo = tamanos[tamanos.length - 1];
  const logaritmico = ejeDeClientesLogaritmico(tamanos);
  const margen = Math.max((maximo - minimo) * 0.05, 0.5);
  const marcas = logaritmico ? marcasUnoDosCinco(minimo, maximo) : tamanos;
  return {
    logaritmico,
    opciones: {
      type: logaritmico ? "logarithmic" : "linear",
      min: logaritmico ? minimo / 1.15 : minimo - margen,
      max: logaritmico ? maximo * 1.15 : maximo + margen,
      title: { display: true, text: "Clientes", color: TINTA_SUAVE, font: { family: FUENTE, size: TAMANO_TEXTO } },
      grid: { display: false },
      border: { color: EJE },
      ticks: { color: TINTA_SUAVE, font: { family: FUENTE, size: TAMANO_TEXTO }, maxRotation: 0, callback: (valor) => String(valor) },
      afterBuildTicks: (eje) => {
        eje.ticks = marcas.map((value) => ({ value }));
      },
    },
  };
}

// Eje vertical: logarítmico con marcas en potencias de `factor`, o lineal desde cero.
function ejeDeValores(valores, definicion) {
  const comunes = {
    grid: { color: CUADRICULA, drawTicks: false },
    border: { display: false },
    ticks: {
      color: TINTA_SUAVE,
      font: { family: FUENTE, size: TAMANO_TEXTO },
      padding: 8,
      callback: (valor) => definicion.formatoEje(valor),
    },
  };
  if (definicion.escala !== "log") {
    return { ...comunes, type: "linear", beginAtZero: true };
  }
  const maximo = Math.max(...valores);
  const marcas = marcasPorPotencias(Math.min(...valores), maximo, definicion.factorMarcas);
  // Si el valor mayor queda pegado al borde superior, se agrega una marca más: deja lugar para el
  // rótulo de esa serie.
  const ultima = marcas[marcas.length - 1];
  if (maximo >= ultima / Math.sqrt(definicion.factorMarcas)) {
    marcas.push(ultima * definicion.factorMarcas);
  }
  return {
    ...comunes,
    type: "logarithmic",
    min: marcas[0],
    max: marcas[marcas.length - 1],
    afterBuildTicks: (eje) => {
      eje.ticks = marcas.map((value) => ({ value }));
    },
  };
}

// Complementos de Chart.js: pequeñas funciones que dibujan sobre el lienzo de la gráfica.

// Fondo blanco, para que la imagen exportada no quede transparente.
const fondoBlanco = {
  id: "fondoBlanco",
  beforeDraw(grafica) {
    const { ctx, width, height } = grafica;
    ctx.save();
    ctx.fillStyle = SUPERFICIE;
    ctx.fillRect(0, 0, width, height);
    ctx.restore();
  },
};

// Línea vertical en el tamaño que señala el puntero.
const cursor = {
  id: "cursor",
  beforeDatasetsDraw(grafica) {
    const activos = grafica.tooltip?.getActiveElements() ?? [];
    if (activos.length === 0) {
      return;
    }
    const { ctx, chartArea } = grafica;
    const x = Math.round(activos[0].element.x) + 0.5;
    ctx.save();
    ctx.strokeStyle = EJE;
    ctx.lineWidth = 1;
    ctx.beginPath();
    ctx.moveTo(x, chartArea.top);
    ctx.lineTo(x, chartArea.bottom);
    ctx.stroke();
    ctx.restore();
  },
};

// Tramos de tamaño (pequeñas, medianas y grandes): una línea vertical entre dos tramos
// consecutivos y el nombre de cada uno sobre la gráfica. Solo se dibujan si hay más de un tramo.
function complementoDeTramos(tamanos, logaritmico) {
  const grupos = TRAMOS.map((tramo) => ({
    nombre: tramo.nombre,
    tamanos: tamanos.filter((clientes) => tramoDe(clientes) === tramo),
  })).filter((grupo) => grupo.tamanos.length > 0);

  return {
    id: "tramos",
    beforeDatasetsDraw(grafica) {
      if (grupos.length < 2) {
        return;
      }
      const { ctx, chartArea, scales } = grafica;
      ctx.save();
      ctx.strokeStyle = EJE;
      ctx.lineWidth = 1;
      ctx.fillStyle = TINTA_SUAVE;
      ctx.font = `${TAMANO_TEXTO}px ${FUENTE}`;
      ctx.textAlign = "center";
      ctx.textBaseline = "bottom";

      let inicio = chartArea.left;
      grafica.limitesDeTramos = []; // Posición horizontal de cada límite: los rótulos evitan cruzarlos.
      grupos.forEach((grupo, indice) => {
        let fin = chartArea.right;
        if (indice + 1 < grupos.length) {
          // El límite se dibuja a mitad de camino entre el último tamaño de un tramo y el primero
          // del siguiente.
          const ultimo = grupo.tamanos[grupo.tamanos.length - 1];
          const siguiente = grupos[indice + 1].tamanos[0];
          const limite = logaritmico ? Math.sqrt(ultimo * siguiente) : (ultimo + siguiente) / 2;
          fin = Math.round(scales.x.getPixelForValue(limite)) + 0.5;
          grafica.limitesDeTramos.push(fin);
          ctx.beginPath();
          ctx.moveTo(fin, chartArea.top - 18);
          ctx.lineTo(fin, chartArea.bottom);
          ctx.stroke();
        }
        if (ctx.measureText(grupo.nombre).width + 8 <= fin - inicio) {
          ctx.fillText(grupo.nombre, (inicio + fin) / 2, chartArea.top - 6);
        }
        inicio = fin;
      });
      ctx.restore();
    },
  };
}

function seSuperponen(a, b) {
  return a.izquierda < b.derecha && b.izquierda < a.derecha && a.arriba < b.abajo && b.arriba < a.abajo;
}

// true si la línea de la serie se corta en algún punto entre las posiciones `desde` y `hasta`.
function hayCorte(serie, desde, hasta) {
  for (let posicion = desde + 1; posicion <= hasta; posicion += 1) {
    if (serie.cortes.has(posicion)) {
      return true;
    }
  }
  return false;
}

// Zonas que un rótulo no debe tapar:
//   datos:   los puntos de todas las series visibles y sus líneas, que se recorren con cajas
//            pequeñas cada pocos píxeles;
//   limites: las líneas que separan los tramos de tamaño.
function zonasOcupadas(grafica) {
  const datos = [];
  const agregar = (x, y, radio) => datos.push({ izquierda: x - radio, derecha: x + radio, arriba: y - radio, abajo: y + radio });
  grafica.data.datasets.forEach((serie, indice) => {
    if (!grafica.isDatasetVisible(indice)) {
      return;
    }
    const elementos = grafica.getDatasetMeta(indice).data;
    let anterior = null;
    serie.data.forEach((punto, posicion) => {
      if (punto.y === null) {
        anterior = null;
        return;
      }
      const actual = elementos[posicion];
      if (anterior && !hayCorte(serie, anterior.posicion, posicion)) {
        const pasos = Math.ceil(Math.hypot(actual.x - anterior.x, actual.y - anterior.y) / 6);
        for (let paso = 1; paso < pasos; paso += 1) {
          const avance = paso / pasos;
          agregar(anterior.x + (actual.x - anterior.x) * avance, anterior.y + (actual.y - anterior.y) * avance, 2);
        }
      }
      agregar(actual.x, actual.y, 6);
      anterior = { x: actual.x, y: actual.y, posicion };
    });
  });
  const limites = (grafica.limitesDeTramos ?? []).map((x) => ({
    izquierda: x - 3,
    derecha: x + 3,
    arriba: grafica.chartArea.top,
    abajo: grafica.chartArea.bottom,
  }));
  return { datos, limites };
}

// Nombre de cada serie junto a su último punto, en el color del texto.
//
// Las series que llegan al borde derecho se rotulan a la derecha del punto, en el margen
// reservado; si dos terminan casi en el mismo lugar, sus nombres se apilan. Las que terminan antes
// (un algoritmo exacto que supera su límite) se rotulan junto a su último punto, en el primer
// lugar libre alrededor: se prefiere uno que no cruce las líneas de los tramos, pero si no lo hay
// se acepta cruzarlas, porque son tenues y el texto se dibuja encima. Si todos los lugares taparían
// datos u otro rótulo, la serie queda sin rótulo: la leyenda ya la identifica.
const etiquetasFinales = {
  id: "etiquetasFinales",
  afterDatasetsDraw(grafica) {
    const { ctx, chartArea } = grafica;
    const alBorde = [];
    const intermedias = [];
    grafica.data.datasets.forEach((serie, indice) => {
      if (!grafica.isDatasetVisible(indice)) {
        return;
      }
      let ultimo = -1;
      serie.data.forEach((punto, posicion) => {
        if (punto.y !== null) {
          ultimo = posicion;
        }
      });
      if (ultimo < 0) {
        return;
      }
      const elemento = grafica.getDatasetMeta(indice).data[ultimo];
      const etiqueta = { x: elemento.x, y: elemento.y, texto: serie.label };
      (ultimo === serie.data.length - 1 ? alBorde : intermedias).push(etiqueta);
    });

    ctx.save();
    ctx.fillStyle = TINTA_SUAVE;
    ctx.font = `${TAMANO_TEXTO}px ${FUENTE}`;
    ctx.textBaseline = "middle";
    const { datos: ocupadas, limites } = zonasOcupadas(grafica); // Los rótulos se agregan a `ocupadas`.
    const mitadDeLinea = ALTO_LINEA / 2;
    const libre = (caja, zonas) => !zonas.some((zona) => seSuperponen(zona, caja));

    // Al borde derecho: se agrupan las que quedarían a menos de una línea de distancia.
    alBorde.sort((a, b) => a.y - b.y);
    const grupos = [];
    for (const etiqueta of alBorde) {
      const grupo = grupos[grupos.length - 1];
      if (grupo && etiqueta.y - grupo[grupo.length - 1].y < ALTO_LINEA) {
        grupo.push(etiqueta);
      } else {
        grupos.push([etiqueta]);
      }
    }
    ctx.textAlign = "left";
    for (const grupo of grupos) {
      const centro = grupo.reduce((suma, etiqueta) => suma + etiqueta.y, 0) / grupo.length;
      grupo.forEach((etiqueta, posicion) => {
        const y = centro + (posicion - (grupo.length - 1) / 2) * ALTO_LINEA;
        const x = etiqueta.x + 10;
        ctx.fillText(etiqueta.texto, x, y);
        ocupadas.push({ izquierda: x, derecha: x + ctx.measureText(etiqueta.texto).width, arriba: y - mitadDeLinea, abajo: y + mitadDeLinea });
      });
    }

    // Antes del borde: centrado sobre el punto, arriba a la izquierda, arriba a la derecha, a la
    // derecha, abajo a la derecha y abajo a la izquierda, en ese orden.
    for (const etiqueta of intermedias) {
      const ancho = ctx.measureText(etiqueta.texto).width;
      const posiciones = [
        { alineacion: "center", x: etiqueta.x, y: etiqueta.y - 16 },
        { alineacion: "right", x: etiqueta.x - 8, y: etiqueta.y - 15 },
        { alineacion: "left", x: etiqueta.x + 8, y: etiqueta.y - 15 },
        { alineacion: "left", x: etiqueta.x + 12, y: etiqueta.y },
        { alineacion: "left", x: etiqueta.x + 8, y: etiqueta.y + 15 },
        { alineacion: "right", x: etiqueta.x - 8, y: etiqueta.y + 15 },
      ];
      const candidatas = posiciones
        .map((posicion) => {
          const desplazamiento = { left: 0, center: ancho / 2, right: ancho }[posicion.alineacion];
          const izquierda = posicion.x - desplazamiento;
          return {
            ...posicion,
            caja: { izquierda, derecha: izquierda + ancho, arriba: posicion.y - mitadDeLinea, abajo: posicion.y + mitadDeLinea },
          };
        })
        .filter(
          ({ caja }) =>
            caja.izquierda >= chartArea.left && caja.derecha <= chartArea.right &&
            caja.arriba >= chartArea.top && caja.abajo <= chartArea.bottom,
        );
      const elegida =
        candidatas.find(({ caja }) => libre(caja, ocupadas) && libre(caja, limites)) ??
        candidatas.find(({ caja }) => libre(caja, ocupadas));
      if (elegida) {
        ctx.textAlign = elegida.alineacion;
        ctx.fillText(etiqueta.texto, elegida.x, elegida.y);
        ocupadas.push(elegida.caja);
      }
    }
    ctx.restore();
  },
};

// Ancho del nombre más largo, para reservar a la derecha el espacio de los rótulos.
function anchoDeEtiquetas(nombres) {
  const contexto = document.createElement("canvas").getContext("2d");
  contexto.font = `${TAMANO_TEXTO}px ${FUENTE}`;
  return Math.max(...nombres.map((nombre) => contexto.measureText(nombre).width));
}

// Crea una gráfica de líneas en `lienzo` a partir del resumen de un experimento.
//
// definicion:
//   algoritmos    algoritmos que se muestran (nombres de la API);
//   valor         función que toma la celda de un tamaño y algoritmo y devuelve el número;
//   escala        "log" o "lineal" para el eje vertical;
//   factorMarcas  con escala "log", separación entre marcas (10: décadas);
//   minimo        con escala "log", valor más pequeño representable (los menores suben a él);
//   formatoEje    texto de una marca del eje vertical;
//   formatoValor  texto de un valor en el recuadro que aparece al pasar el puntero;
//   cortarAlCambiarReferencia  si es true, la línea no une dos tamaños cuya referencia de calidad
//                 es distinta (óptimo y mejor ruta encontrada), porque sus valores no son comparables.
//
// Devuelve la gráfica de Chart.js, o null si ningún algoritmo tiene datos.
export function crearGrafica(lienzo, resumen, definicion) {
  // Posiciones donde se corta la línea: la del primer tamaño con una referencia distinta a la del
  // tamaño anterior.
  const cortes = new Set();
  if (definicion.cortarAlCambiarReferencia) {
    resumen.filas.forEach((fila, posicion) => {
      if (posicion > 0 && fila.tipoReferencia !== resumen.filas[posicion - 1].tipoReferencia) {
        cortes.add(posicion);
      }
    });
  }

  const leer = (celda) => {
    const valor = celda ? definicion.valor(celda) : null;
    if (valor === null || valor === undefined) {
      return null;
    }
    // En un eje logarítmico no se puede representar el cero.
    return definicion.escala === "log" ? Math.max(valor, definicion.minimo) : valor;
  };

  const series = definicion.algoritmos
    .filter((api) => resumen.algoritmos.includes(api))
    .map((api) => ({
      api,
      label: nombreDeAlgoritmo(api),
      data: resumen.filas.map((fila) => ({ x: fila.clientes, y: leer(fila.celdas[api]) })),
      borderColor: COLOR_DE_ALGORITMO[api],
      backgroundColor: COLOR_DE_ALGORITMO[api],
      borderWidth: 2,
      borderJoinStyle: "round",
      borderCapStyle: "round",
      tension: 0,
      // Punto de 8 px del color de la serie, con un anillo blanco que lo separa de las líneas.
      pointRadius: 5,
      pointHoverRadius: 7,
      pointBackgroundColor: COLOR_DE_ALGORITMO[api],
      pointBorderColor: SUPERFICIE,
      pointBorderWidth: 2,
      pointHoverBorderWidth: 2,
      cortes,
      // Un tramo de línea que cruza un corte se dibuja transparente; los puntos se mantienen.
      segment: {
        borderColor: (tramo) =>
          hayCorte({ cortes }, tramo.p0DataIndex, tramo.p1DataIndex) ? "transparent" : undefined,
      },
    }))
    .filter((serie) => serie.data.some((punto) => punto.y !== null));
  if (series.length === 0) {
    return null;
  }

  const valores = series.flatMap((serie) => serie.data.map((punto) => punto.y).filter((y) => y !== null));
  const ejeX = ejeDeClientes(resumen.tamanos);

  return new Chart(lienzo, {
    type: "line",
    data: { datasets: series },
    plugins: [fondoBlanco, cursor, complementoDeTramos(resumen.tamanos, ejeX.logaritmico), etiquetasFinales],
    options: {
      responsive: true,
      maintainAspectRatio: false,
      animation: false,
      // Al menos el doble de resolución, para que la imagen exportada se vea nítida en el informe.
      devicePixelRatio: Math.max(window.devicePixelRatio || 1, 2),
      // El puntero no tiene que tocar una línea: basta con acercarse a un tamaño.
      interaction: { mode: "index", intersect: false },
      layout: { padding: { top: 26, right: anchoDeEtiquetas(series.map((serie) => serie.label)) + 16 } },
      scales: { x: ejeX.opciones, y: ejeDeValores(valores, definicion) },
      plugins: {
        legend: {
          display: series.length >= 2,
          position: "bottom",
          align: "start",
          labels: {
            usePointStyle: true,
            pointStyleWidth: 22,
            font: { family: FUENTE, size: TAMANO_TEXTO },
            // La marca de cada serie es un trazo de su color, como su línea. Por defecto Chart.js
            // usaría el estilo de los puntos, cuyo borde es blanco.
            generateLabels: (grafica) =>
              grafica.data.datasets.map((serie, indice) => ({
                text: serie.label,
                datasetIndex: indice,
                hidden: !grafica.isDatasetVisible(indice),
                fontColor: TINTA_SUAVE,
                strokeStyle: serie.borderColor,
                fillStyle: serie.borderColor,
                lineWidth: 2,
                pointStyle: "line",
              })),
          },
        },
        tooltip: {
          backgroundColor: SUPERFICIE,
          borderColor: EJE,
          borderWidth: 1,
          titleColor: TINTA_SUAVE,
          bodyColor: TINTA,
          footerColor: TINTA_SUAVE,
          titleFont: { family: FUENTE, size: TAMANO_TEXTO, weight: "normal" },
          bodyFont: { family: FUENTE, size: 13, weight: "600" },
          footerFont: { family: FUENTE, size: TAMANO_TEXTO, weight: "normal" },
          padding: 10,
          boxPadding: 6,
          usePointStyle: true,
          callbacks: {
            title: (elementos) => (elementos.length === 0 ? "" : `${elementos[0].parsed.x} clientes`),
            // Primero el valor, que es lo que se busca; después el algoritmo.
            label: (elemento) => `${definicion.formatoValor(elemento.parsed.y)}   ${elemento.dataset.label}`,
            labelPointStyle: () => ({ pointStyle: "line", rotation: 0 }),
            labelColor: (elemento) => ({
              borderColor: elemento.dataset.borderColor,
              backgroundColor: elemento.dataset.borderColor,
              borderWidth: 2,
            }),
            // Los algoritmos sin valor en ese tamaño se listan con su motivo.
            footer: (elementos) => {
              if (elementos.length === 0) {
                return "";
              }
              const fila = resumen.filas[elementos[0].dataIndex];
              return series
                .filter((serie) => serie.data[elementos[0].dataIndex].y === null)
                .map((serie) => {
                  const celda = fila.celdas[serie.api];
                  return `${serie.label}: ${celda ? textoDeEstado(celda.estado).toLowerCase() : "sin datos"}`;
                });
            },
          },
        },
      },
    },
  });
}
