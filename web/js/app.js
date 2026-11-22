// Página "Rutas": guarda el estado (ubicaciones y resultados), atiende los controles y coordina el
// mapa, la API y la presentación de los resultados.

import { ErrorApi, resolverInstancia } from "./api.js";
import { descargarTexto } from "./descargas.js";
import {
  crearInstancia,
  idDeUbicacion,
  instanciaComoTexto,
  leerInstancia,
  nombreDeUbicacion,
  nombrePorDefecto,
  normalizarId,
} from "./instancia.js";
import { crearMapa } from "./mapa.js";
import {
  ALGORITMOS,
  algoritmoPorDefecto,
  crearDescripcionDeRuta,
  crearMensajes,
  crearRecomendacion,
  crearResumenDeRuta,
  crearTabla,
  textoDeReferencia,
} from "./resultados.js";

// Valores por defecto, reemplazados por los de config.js cuando existen.
const configuracion = {
  claveGoogleMaps: "",
  centroInicial: { latitud: -12.0464, longitud: -77.0428 },
  zoomInicial: 12,
  maxClientes: 200,
  ...window.ROUTEOPT_CONFIG,
};

const estado = {
  ubicaciones: [], // {latitud, longitud, nombre}; la posición 0 es el almacén.
  respuesta: null, // Última respuesta de la API, válida mientras no cambien las ubicaciones.
  algoritmoMostrado: null, // Algoritmo cuya ruta está dibujada (nombre de la API).
  resolviendo: false,
  version: 0, // Aumenta con cada cambio de ubicaciones: descarta respuestas que llegan tarde.
};

let mapa = null; // Queda en null si Google Maps no se pudo cargar.

const elementos = Object.fromEntries(
  [
    "nombre-instancia", "cargar", "guardar", "limpiar", "archivo", "conteo", "ayuda-ubicaciones",
    "lista-ubicaciones", "cantidad-azar", "agregar-azar", "algoritmos", "resolver", "mapa",
    "aviso-mapa", "estado", "resultados", "resumen-ruta", "recomendacion", "tabla-resultados",
    "referencia", "mensajes", "ruta-mostrada", "exportar",
  ].map((id) => [id, document.getElementById(id)]),
);

// Mensajes al usuario.

// tipo: "info" o "error". Sin mensajes, el recuadro se oculta.
function mostrarEstado(tipo, mensajes = []) {
  const recuadro = elementos.estado;
  recuadro.replaceChildren();
  recuadro.hidden = mensajes.length === 0;
  recuadro.className = `estado-pagina estado-pagina--${tipo}`;
  for (const mensaje of mensajes) {
    const parrafo = document.createElement("p");
    parrafo.textContent = mensaje;
    recuadro.append(parrafo);
  }
}

function mostrarAvisoDelMapa(lineas) {
  const aviso = elementos["aviso-mapa"];
  aviso.replaceChildren();
  for (const linea of lineas) {
    const parrafo = document.createElement("p");
    parrafo.textContent = linea;
    aviso.append(parrafo);
  }
  aviso.hidden = false;
}

function idDeInstancia() {
  return normalizarId(elementos["nombre-instancia"].value);
}

function clavesElegidas() {
  return ALGORITMOS.filter((algoritmo) => document.getElementById(`algoritmo-${algoritmo.clave}`).checked).map(
    (algoritmo) => algoritmo.clave,
  );
}

// Dibujo de la página a partir del estado.

function resultadoMostrado() {
  return estado.respuesta?.resultados.find((resultado) => resultado.algoritmo === estado.algoritmoMostrado) ?? null;
}

function dibujarMapa() {
  if (!mapa) {
    return;
  }
  const resultado = resultadoMostrado();
  // Lugar de cada ubicación en la ruta mostrada: 1 para la primera parada después del almacén.
  const ordenDeVisita = [];
  if (resultado) {
    resultado.ruta.slice(1, -1).forEach((posicion, indice) => {
      ordenDeVisita[posicion] = indice + 1;
    });
  }
  mapa.dibujarUbicaciones(estado.ubicaciones, ordenDeVisita);
  mapa.dibujarRuta(estado.ubicaciones, resultado ? resultado.ruta : null);
}

function dibujarLista() {
  const clientes = Math.max(0, estado.ubicaciones.length - 1);
  elementos.conteo.textContent =
    estado.ubicaciones.length === 0 ? "" : `(almacén y ${clientes} ${clientes === 1 ? "cliente" : "clientes"})`;

  let ayuda = "Arrastra un marcador para moverlo. Haz clic en el mapa para agregar más clientes.";
  if (estado.ubicaciones.length === 0) {
    ayuda = "Haz clic en el mapa para colocar el almacén.";
  } else if (estado.ubicaciones.length === 1) {
    ayuda = "Haz clic en el mapa para agregar clientes.";
  }
  if (!mapa) {
    // Sin mapa no se pueden marcar puntos.
    ayuda = estado.ubicaciones.length === 0 ? "Carga una instancia desde un archivo." : "";
  }
  elementos["ayuda-ubicaciones"].textContent = ayuda;

  const lista = elementos["lista-ubicaciones"];
  lista.replaceChildren();
  estado.ubicaciones.forEach((ubicacion, posicion) => {
    const fila = document.createElement("li");

    const id = document.createElement("span");
    id.className = posicion === 0 ? "ubicacion__id ubicacion__id--almacen" : "ubicacion__id";
    id.textContent = idDeUbicacion(posicion);

    const nombre = document.createElement("input");
    nombre.type = "text";
    nombre.value = nombreDeUbicacion(ubicacion, posicion);
    nombre.maxLength = 60;
    nombre.setAttribute("aria-label", `Nombre de ${idDeUbicacion(posicion)}`);
    nombre.addEventListener("change", () => renombrarUbicacion(posicion, nombre.value));

    const eliminar = document.createElement("button");
    eliminar.type = "button";
    eliminar.className = "boton-icono";
    eliminar.textContent = "×";
    eliminar.title = `Eliminar ${idDeUbicacion(posicion)}`;
    eliminar.setAttribute("aria-label", eliminar.title);
    eliminar.addEventListener("click", () => eliminarUbicacion(posicion));

    fila.append(id, nombre, eliminar);
    lista.append(fila);
  });
}

function dibujarControles() {
  const hayClientes = estado.ubicaciones.length >= 2;
  elementos.resolver.disabled = estado.resolviendo || !hayClientes || clavesElegidas().length === 0;
  elementos.resolver.textContent = estado.resolviendo ? "Resolviendo…" : "Resolver";
  elementos.guardar.disabled = !hayClientes;
  elementos.limpiar.disabled = estado.ubicaciones.length === 0;
  elementos["agregar-azar"].disabled = !mapa || estado.ubicaciones.length === 0;
}

function dibujarResultados() {
  const respuesta = estado.respuesta;
  elementos.resultados.hidden = respuesta === null;
  if (respuesta === null) {
    return;
  }
  elementos.recomendacion.replaceChildren(crearRecomendacion(respuesta));
  elementos["tabla-resultados"].replaceChildren(crearTabla(respuesta, estado.algoritmoMostrado, elegirRuta));
  elementos.referencia.textContent = textoDeReferencia(respuesta);

  const mensajes = crearMensajes(respuesta);
  elementos.mensajes.replaceChildren(...(mensajes ? [mensajes] : []));

  const resultado = resultadoMostrado();
  elementos["resumen-ruta"].replaceChildren(...(resultado ? [crearResumenDeRuta(resultado)] : []));
  elementos["ruta-mostrada"].replaceChildren(
    ...(resultado ? [crearDescripcionDeRuta(resultado, estado.ubicaciones)] : []),
  );
}

// Después de resolver, si el comienzo de los resultados quedó fuera de la pantalla (por ejemplo, en
// un teléfono, donde van debajo del panel), se desplaza la página hasta él. Si ya se ve, no se mueve.
function mostrarResultadosSiNoSeVen() {
  const resumen = elementos["resumen-ruta"].getBoundingClientRect();
  if (resumen.top < 0 || resumen.bottom > window.innerHeight) {
    elementos.resultados.scrollIntoView({ block: "start" });
  }
}

function dibujarTodo() {
  dibujarLista();
  dibujarControles();
  dibujarResultados();
  dibujarMapa();
}

// Cambios del estado.

// Las ubicaciones cambiaron: los resultados anteriores ya no corresponden a la instancia.
function alCambiarUbicaciones() {
  estado.version += 1;
  estado.respuesta = null;
  estado.algoritmoMostrado = null;
  mostrarEstado("info");
  dibujarTodo();
}

function agregarUbicaciones(puntos) {
  const libres = configuracion.maxClientes + 1 - estado.ubicaciones.length;
  for (const punto of puntos.slice(0, Math.max(0, libres))) {
    estado.ubicaciones.push({ latitud: punto.latitud, longitud: punto.longitud, nombre: null });
  }
  alCambiarUbicaciones();
  if (puntos.length > libres) {
    mostrarEstado("error", [`El mapa admite como máximo ${configuracion.maxClientes} clientes.`]);
  }
}

function eliminarUbicacion(posicion) {
  estado.ubicaciones.splice(posicion, 1);
  alCambiarUbicaciones();
}

function moverUbicacion(posicion, punto) {
  estado.ubicaciones[posicion].latitud = punto.latitud;
  estado.ubicaciones[posicion].longitud = punto.longitud;
  alCambiarUbicaciones();
}

// Cambiar un nombre no altera las distancias: los resultados se conservan.
function renombrarUbicacion(posicion, texto) {
  const nombre = texto.trim();
  estado.ubicaciones[posicion].nombre = nombre === "" || nombre === nombrePorDefecto(posicion) ? null : nombre;
  dibujarTodo();
}

function elegirRuta(algoritmo) {
  estado.algoritmoMostrado = algoritmo;
  dibujarResultados();
  dibujarMapa();
}

// Acciones de los botones.

async function resolver() {
  const version = estado.version;
  let recibida = false;
  estado.resolviendo = true;
  dibujarControles();
  mostrarEstado("info");
  try {
    const instancia = crearInstancia(idDeInstancia(), estado.ubicaciones);
    const respuesta = await resolverInstancia(instancia, clavesElegidas());
    if (version === estado.version) {
      estado.respuesta = respuesta;
      estado.algoritmoMostrado = algoritmoPorDefecto(respuesta);
      recibida = true;
    }
  } catch (error) {
    if (version === estado.version) {
      mostrarEstado("error", error instanceof ErrorApi ? error.errores : [`Error inesperado: ${error.message}`]);
    }
  } finally {
    estado.resolviendo = false;
    dibujarTodo();
  }
  if (recibida) {
    mostrarResultadosSiNoSeVen();
  }
}

async function cargarArchivo(archivo) {
  try {
    const instancia = leerInstancia(await archivo.text());
    elementos["nombre-instancia"].value = instancia.id;
    estado.ubicaciones = instancia.ubicaciones;
    alCambiarUbicaciones();
    mapa?.encuadrar(estado.ubicaciones);
    const clientes = instancia.ubicaciones.length - 1;
    mostrarEstado("info", [`Instancia "${instancia.id}" cargada: almacén y ${clientes} clientes.`, ...instancia.avisos]);
  } catch (error) {
    mostrarEstado("error", [`No se pudo cargar "${archivo.name}": ${error.message}`]);
  }
}

function guardarInstancia() {
  const id = idDeInstancia();
  descargarTexto(`${id}.json`, instanciaComoTexto(id, estado.ubicaciones), "application/json");
}

// El archivo exportado es la lista de resultados, con el mismo formato que los del modo experimento.
// Lleva el nombre actual de la instancia, para que coincida con el archivo que genera "Guardar"
// aunque el nombre se haya cambiado después de resolver.
function exportarResultados() {
  const id = idDeInstancia();
  const resultados = estado.respuesta.resultados.map((resultado) => ({ ...resultado, instancia: id }));
  descargarTexto(`resultados_${id}.json`, `${JSON.stringify(resultados, null, 2)}\n`, "application/json");
}

function agregarAlAzar() {
  const cantidad = Number.parseInt(elementos["cantidad-azar"].value, 10);
  if (!Number.isInteger(cantidad) || cantidad < 1) {
    mostrarEstado("error", ["La cantidad de clientes al azar debe ser un número entero mayor que cero."]);
    return;
  }
  agregarUbicaciones(mapa.puntosAlAzar(cantidad));
}

// Inicio de la página.

function crearCasillasDeAlgoritmos() {
  for (const algoritmo of ALGORITMOS) {
    const etiqueta = document.createElement("label");
    const casilla = document.createElement("input");
    casilla.type = "checkbox";
    casilla.id = `algoritmo-${algoritmo.clave}`;
    casilla.checked = true;
    casilla.addEventListener("change", dibujarControles);
    etiqueta.append(casilla, ` ${algoritmo.nombre}`);
    elementos.algoritmos.append(etiqueta);
  }
}

async function iniciarMapa() {
  const clave = configuracion.claveGoogleMaps;
  if (!clave || clave === "PEGAR_AQUI_LA_CLAVE") {
    mostrarAvisoDelMapa([
      "Falta la clave de Google Maps.",
      "Copia web/config.ejemplo.js como web/config.js, pega tu clave y vuelve a cargar la página.",
      "Sin el mapa todavía puedes cargar una instancia desde un archivo y resolverla.",
    ]);
    return;
  }
  try {
    mapa = await crearMapa(elementos.mapa, configuracion, {
      alHacerClic: (punto) => agregarUbicaciones([punto]),
      alMover: moverUbicacion,
      alFallarClave: () =>
        mostrarAvisoDelMapa([
          "Google rechazó la clave de la API.",
          "Revisa la clave en web/config.js y que admita Maps JavaScript API.",
        ]),
    });
  } catch (error) {
    mostrarAvisoDelMapa([error.message, "Sin el mapa todavía puedes cargar una instancia desde un archivo y resolverla."]);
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
elementos.guardar.addEventListener("click", guardarInstancia);
elementos.limpiar.addEventListener("click", () => {
  estado.ubicaciones = [];
  alCambiarUbicaciones();
});
elementos["agregar-azar"].addEventListener("click", agregarAlAzar);
elementos.resolver.addEventListener("click", resolver);
elementos.exportar.addEventListener("click", exportarResultados);
// El nombre se muestra ya normalizado al salir del campo.
elementos["nombre-instancia"].addEventListener("change", () => {
  elementos["nombre-instancia"].value = idDeInstancia();
});

crearCasillasDeAlgoritmos();
dibujarTodo();
await iniciarMapa();
dibujarTodo();
