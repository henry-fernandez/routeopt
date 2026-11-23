// Configuración local de la interfaz web de RouteOpt.
//
// Copiar este archivo como config.js (en esta misma carpeta) y pegar la clave de Google Maps
// Platform. config.js no se sube al repositorio: está en .gitignore.

window.ROUTEOPT_CONFIG = {
  // Clave de la API de Google Maps (Maps JavaScript API).
  claveGoogleMaps: "PEGAR_AQUI_LA_CLAVE",

  // Zona que muestra el mapa al abrir la página.
  centroInicial: { latitud: -12.0464, longitud: -77.0428 },
  zoomInicial: 12,

  // Máximo de clientes que se pueden colocar en el mapa con clics o al azar. No limita las
  // instancias cargadas desde un archivo.
  maxClientes: 200,
};
