// Presentación de los resultados de la API en la página "Rutas": recomendación, tabla comparativa y
// texto de la ruta. También reúne lo que comparten las dos páginas: los nombres de los algoritmos,
// el formato de los números y la creación de elementos. Estas funciones no guardan estado.

import { idDeUbicacion, nombreDeUbicacion } from "./instancia.js";

// Los cuatro algoritmos, en el orden en que los devuelve el servidor.
//   clave:  nombre que se envía en la solicitud;
//   api:    nombre que aparece en la respuesta;
//   nombre: texto que se muestra al usuario.
export const ALGORITMOS = [
  { clave: "backtracking", api: "Backtracking", nombre: "Backtracking" },
  { clave: "heldkarp", api: "HeldKarp", nombre: "Held-Karp" },
  { clave: "primdfs", api: "PrimDfs", nombre: "Prim + DFS" },
  { clave: "nearest", api: "NearestNeighbor", nombre: "Nearest Neighbor" },
];

const TEXTO_ESTADO = {
  Completado: "Completado",
  NoAplicable: "No aplicable",
  LimiteExcedido: "Límite excedido",
  Error: "Error",
};

export const SIN_DATO = "—";

export function nombreDeAlgoritmo(api) {
  return ALGORITMOS.find((algoritmo) => algoritmo.api === api)?.nombre ?? api;
}

export function textoDeEstado(estado) {
  return TEXTO_ESTADO[estado] ?? estado;
}

// Formato de los números. Se usa el punto decimal, como en la línea de comandos.

export function formatearDistancia(metros) {
  return `${(metros / 1000).toFixed(2)} km`;
}

export function formatearTiempo(milisegundos) {
  if (milisegundos < 1) {
    return `${milisegundos.toFixed(4)} ms`;
  }
  if (milisegundos < 1000) {
    return `${milisegundos.toFixed(2)} ms`;
  }
  return `${(milisegundos / 1000).toFixed(2)} s`;
}

// En KB y MB de 1024 bytes, igual que routeopt.
export function formatearMemoria(bytes) {
  if (bytes < 1024) {
    return `${bytes} B`;
  }
  const kb = bytes / 1024;
  return kb < 1024 ? `${kb.toFixed(1)} KB` : `${(kb / 1024).toFixed(1)} MB`;
}

export function formatearEntero(valor) {
  return valor.toLocaleString("en-US"); // 20,054,052
}

// Elemento HTML con una clase y un texto opcionales. El texto se asigna con textContent, nunca
// como HTML.
export function crearElemento(etiqueta, clase, texto) {
  const elemento = document.createElement(etiqueta);
  if (clase) {
    elemento.className = clase;
  }
  if (texto !== undefined) {
    elemento.textContent = texto;
  }
  return elemento;
}

// Algoritmo cuya ruta se muestra al recibir una respuesta: el recomendado si completó; si no, el
// de menor costo entre los que completaron. Devuelve null si ninguno tiene ruta.
export function algoritmoPorDefecto(respuesta) {
  const completados = respuesta.resultados.filter((resultado) => resultado.estado === "Completado");
  if (completados.length === 0) {
    return null;
  }
  const recomendado = completados.find((resultado) => resultado.algoritmo === respuesta.recomendacion.algoritmo);
  if (recomendado) {
    return recomendado.algoritmo;
  }
  return completados.reduce((mejor, actual) => (actual.costoTotal < mejor.costoTotal ? actual : mejor)).algoritmo;
}

// Párrafo con la recomendación: el algoritmo y el motivo que da el servidor.
export function crearRecomendacion(respuesta) {
  const { algoritmo, motivo } = respuesta.recomendacion;
  const parrafo = crearElemento("p", "recomendacion");
  parrafo.append(crearElemento("strong", "", `Recomendación: ${nombreDeAlgoritmo(algoritmo)}. `), `${motivo}.`);
  return parrafo;
}

// Tabla comparativa. Cada algoritmo que completó tiene un botón de opción para elegir su ruta;
// al elegirlo se llama a alElegir(nombre del algoritmo en la API).
export function crearTabla(respuesta, algoritmoMostrado, alElegir) {
  const tabla = crearElemento("table", "tabla");
  const cabecera = tabla.createTHead().insertRow();
  const columnas = [
    ["Ruta", ""],
    ["Algoritmo", ""],
    ["Estado", ""],
    ["Costo", "numero"],
    ["Desviación", "numero"],
    ["Tiempo", "numero"],
    ["Memoria", "numero"],
    ["Operaciones", "numero"],
    ["Estados", "numero"],
  ];
  for (const [titulo, clase] of columnas) {
    const celda = crearElemento("th", clase, titulo);
    celda.scope = "col";
    cabecera.append(celda);
  }

  const cuerpo = tabla.createTBody();
  for (const resultado of respuesta.resultados) {
    const fila = cuerpo.insertRow();
    const completado = resultado.estado === "Completado";
    const nombre = nombreDeAlgoritmo(resultado.algoritmo);

    // Botón de opción para mostrar la ruta en el mapa.
    const celdaRuta = fila.insertCell();
    if (completado) {
      const opcion = crearElemento("input");
      opcion.type = "radio";
      opcion.name = "ruta-mostrada";
      opcion.checked = resultado.algoritmo === algoritmoMostrado;
      opcion.setAttribute("aria-label", `Mostrar la ruta de ${nombre}`);
      opcion.addEventListener("change", () => alElegir(resultado.algoritmo));
      celdaRuta.append(opcion);
      // Un clic en cualquier parte de la fila también la elige.
      fila.classList.add("fila-elegible");
      fila.addEventListener("click", (evento) => {
        if (evento.target !== opcion) {
          opcion.click();
        }
      });
    }
    if (resultado.algoritmo === algoritmoMostrado) {
      fila.classList.add("fila-mostrada");
    }

    const celdaNombre = fila.insertCell();
    celdaNombre.append(nombre);
    if (resultado.algoritmo === respuesta.recomendacion.algoritmo) {
      celdaNombre.append(" ", crearElemento("span", "etiqueta", "Recomendado"));
    }

    fila.insertCell().append(
      crearElemento("span", `estado estado--${resultado.estado}`, textoDeEstado(resultado.estado)),
    );

    const metricas = resultado.metricas;
    const numeros = [
      resultado.costoTotal === null ? SIN_DATO : formatearDistancia(resultado.costoTotal),
      resultado.desviacionPct === null ? SIN_DATO : `${resultado.desviacionPct.toFixed(2)} %`,
      metricas ? formatearTiempo(metricas.tiempoMs) : SIN_DATO,
      metricas ? formatearMemoria(metricas.memoriaBytes) : SIN_DATO,
      metricas ? formatearEntero(metricas.operaciones) : SIN_DATO,
      metricas && metricas.estadosProcesados !== null ? formatearEntero(metricas.estadosProcesados) : SIN_DATO,
    ];
    for (const texto of numeros) {
      const celda = fila.insertCell();
      celda.className = "numero";
      celda.textContent = texto;
    }
  }
  return tabla;
}

// Nota bajo la tabla: contra qué se calcula la desviación.
export function textoDeReferencia(respuesta) {
  const tipo = respuesta.resultados.find((resultado) => resultado.tipoReferencia !== null)?.tipoReferencia;
  if (tipo === "optimo") {
    return "Desviación: diferencia con la ruta óptima, obtenida por un algoritmo exacto.";
  }
  if (tipo === "mejorConocida") {
    return "Desviación: diferencia con la mejor ruta encontrada; ningún algoritmo exacto se ejecutó.";
  }
  return "";
}

// Lista con el mensaje de cada algoritmo que tiene uno (garantía de Prim + DFS, motivo de un
// límite excedido, etc.). Devuelve null si no hay mensajes.
export function crearMensajes(respuesta) {
  const conMensaje = respuesta.resultados.filter((resultado) => resultado.mensaje !== null);
  if (conMensaje.length === 0) {
    return null;
  }
  const lista = crearElemento("ul", "mensajes");
  for (const resultado of conMensaje) {
    const elemento = crearElemento("li");
    elemento.append(crearElemento("strong", "", `${nombreDeAlgoritmo(resultado.algoritmo)}: `), `${resultado.mensaje}.`);
    lista.append(elemento);
  }
  return lista;
}

// Descripción de la ruta de un resultado: sus paradas en orden, con el id y el nombre de cada una.
export function crearDescripcionDeRuta(resultado, ubicaciones) {
  const contenedor = crearElemento("div", "ruta");
  contenedor.append(
    crearElemento(
      "p",
      "ruta__titulo",
      `Ruta de ${nombreDeAlgoritmo(resultado.algoritmo)}: ${formatearDistancia(resultado.costoTotal)} en línea recta`,
    ),
  );
  const paradas = crearElemento("ol", "ruta__paradas");
  for (const posicion of resultado.ruta) {
    const parada = crearElemento("li");
    parada.append(
      crearElemento("span", posicion === 0 ? "ruta__id ruta__id--almacen" : "ruta__id", idDeUbicacion(posicion)),
      ` ${nombreDeUbicacion(ubicaciones[posicion], posicion)}`,
    );
    paradas.append(parada);
  }
  contenedor.append(paradas);
  return contenedor;
}
