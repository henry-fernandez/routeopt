// Mapa de Google: carga de la API, marcadores de las ubicaciones y dibujo de la ruta.
//
// Google Maps solo aporta el mapa y las coordenadas de los puntos elegidos. Las distancias y el
// orden de visita los calcula el servidor de RouteOpt.

import { idDeUbicacion, nombreDeUbicacion } from "./instancia.js";

const URL_GOOGLE_MAPS = "https://maps.googleapis.com/maps/api/js";

// Color de la ruta: el mismo de la hoja de estilos (--ruta), que lo usa también en el texto.
const COLOR_RUTA = getComputedStyle(document.documentElement).getPropertyValue("--ruta").trim() || "#b93d0c";

// Agrega a la página el script de Google Maps y espera a que esté listo.
function cargarGoogleMaps(clave) {
  return new Promise((resolver, rechazar) => {
    // Google llama a esta función global cuando termina de cargar.
    window.__routeoptMapaListo = resolver;

    const parametros = new URLSearchParams({
      key: clave,
      loading: "async",
      callback: "__routeoptMapaListo",
      language: "es",
    });
    const script = document.createElement("script");
    script.src = `${URL_GOOGLE_MAPS}?${parametros}`;
    script.onerror = () =>
      rechazar(new Error("No se pudo cargar Google Maps. Revisa la conexión a Internet."));
    document.head.append(script);
  });
}

// Latitud y longitud de una posición de Google, que puede venir como objeto con funciones
// (LatLng) o con propiedades ({lat, lng}).
function aCoordenadas(posicion) {
  const valor = (campo) => (typeof posicion[campo] === "function" ? posicion[campo]() : posicion[campo]);
  return { latitud: valor("lat"), longitud: valor("lng") };
}

// Etiqueta de un marcador: el id de la ubicación y, si hay una ruta dibujada, su posición en ella.
function crearEtiqueta(posicion, orden) {
  const etiqueta = document.createElement("div");
  etiqueta.className = posicion === 0 ? "marcador marcador--almacen" : "marcador";
  etiqueta.textContent = idDeUbicacion(posicion);
  if (orden !== undefined) {
    const insignia = document.createElement("span");
    insignia.className = "marcador__orden";
    insignia.textContent = String(orden);
    etiqueta.append(insignia);
  }
  return etiqueta;
}

// Crea el mapa dentro de `contenedor`. Lanza un Error si Google Maps no se puede cargar.
//
// manejadores:
//   alHacerClic({latitud, longitud})        clic en un punto libre del mapa;
//   alMover(posicion, {latitud, longitud})  se arrastró el marcador de esa ubicación;
//   alFallarClave()                         Google rechazó la clave después de cargar.
export async function crearMapa(contenedor, configuracion, manejadores) {
  // Google llama a esta función global si la clave no es válida para esta página.
  window.gm_authFailure = () => manejadores.alFallarClave();

  await cargarGoogleMaps(configuracion.claveGoogleMaps);
  const { Map, Polyline } = await google.maps.importLibrary("maps");
  const { AdvancedMarkerElement } = await google.maps.importLibrary("marker");
  const { LatLngBounds, SymbolPath } = await google.maps.importLibrary("core");

  const mapa = new Map(contenedor, {
    center: { lat: configuracion.centroInicial.latitud, lng: configuracion.centroInicial.longitud },
    zoom: configuracion.zoomInicial,
    mapId: "DEMO_MAP_ID", // Identificador de prueba de Google; lo exigen los marcadores con HTML.
    clickableIcons: false, // Los comercios del mapa no capturan el clic.
    streetViewControl: false,
    fullscreenControl: false,
    mapTypeControl: false,
  });
  mapa.addListener("click", (evento) => manejadores.alHacerClic(aCoordenadas(evento.latLng)));

  let marcadores = [];
  let tramos = [];

  // Reemplaza todos los marcadores. `ordenDeVisita[i]`, si existe, es el lugar que ocupa la
  // ubicación i en la ruta dibujada (1 para la primera parada después del almacén).
  function dibujarUbicaciones(ubicaciones, ordenDeVisita = []) {
    for (const marcador of marcadores) {
      marcador.map = null;
    }
    marcadores = ubicaciones.map((ubicacion, posicion) => {
      const marcador = new AdvancedMarkerElement({
        map: mapa,
        position: { lat: ubicacion.latitud, lng: ubicacion.longitud },
        content: crearEtiqueta(posicion, ordenDeVisita[posicion]),
        title: nombreDeUbicacion(ubicacion, posicion),
        gmpDraggable: true,
      });
      marcador.addEventListener("gmp-dragend", () => manejadores.alMover(posicion, aCoordenadas(marcador.position)));
      return marcador;
    });
  }

  // Dibuja la ruta como segmentos rectos entre paradas consecutivas, cada uno con una flecha que
  // indica el sentido. `ruta` es la lista de posiciones que devuelve el servidor (empieza y termina
  // en 0); con null se borra la ruta.
  function dibujarRuta(ubicaciones, ruta) {
    for (const tramo of tramos) {
      tramo.setMap(null);
    }
    tramos = [];
    if (!ruta) {
      return;
    }
    const flecha = { path: SymbolPath.FORWARD_CLOSED_ARROW, scale: 3, strokeColor: COLOR_RUTA, fillColor: COLOR_RUTA, fillOpacity: 1 };
    for (let k = 0; k + 1 < ruta.length; k += 1) {
      const origen = ubicaciones[ruta[k]];
      const destino = ubicaciones[ruta[k + 1]];
      tramos.push(
        new Polyline({
          map: mapa,
          path: [
            { lat: origen.latitud, lng: origen.longitud },
            { lat: destino.latitud, lng: destino.longitud },
          ],
          geodesic: true, // Línea recta sobre la superficie terrestre, como la distancia calculada.
          strokeColor: COLOR_RUTA,
          strokeOpacity: 0.9,
          strokeWeight: 3,
          icons: [{ icon: flecha, offset: "50%" }],
          clickable: false,
        }),
      );
    }
  }

  // Ajusta el mapa para que se vean todas las ubicaciones.
  function encuadrar(ubicaciones) {
    if (ubicaciones.length === 0) {
      return;
    }
    const limites = new LatLngBounds();
    for (const ubicacion of ubicaciones) {
      limites.extend({ lat: ubicacion.latitud, lng: ubicacion.longitud });
    }
    mapa.fitBounds(limites, 60); // Margen de 60 px.
    if (ubicaciones.length === 1) {
      mapa.setZoom(configuracion.zoomInicial);
    }
  }

  // Puntos al azar dentro de la zona visible, dejando un margen del 10 % en cada borde.
  function puntosAlAzar(cantidad) {
    const limites = mapa.getBounds();
    if (!limites) {
      return [];
    }
    const sur = limites.getSouthWest().lat();
    const oeste = limites.getSouthWest().lng();
    const alto = limites.getNorthEast().lat() - sur;
    const ancho = limites.getNorthEast().lng() - oeste;
    const puntos = [];
    for (let i = 0; i < cantidad; i += 1) {
      puntos.push({
        latitud: sur + alto * (0.1 + 0.8 * Math.random()),
        longitud: oeste + ancho * (0.1 + 0.8 * Math.random()),
      });
    }
    return puntos;
  }

  return { dibujarUbicaciones, dibujarRuta, encuadrar, puntosAlAzar };
}
