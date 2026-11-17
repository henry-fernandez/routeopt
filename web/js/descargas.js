// Descarga de archivos generados en la propia página, sin pasar por el servidor.

// Descarga lo que hay en `url` con el nombre indicado.
export function descargarUrl(nombreArchivo, url) {
  const enlace = document.createElement("a");
  enlace.href = url;
  enlace.download = nombreArchivo;
  enlace.click();
}

// Descarga un texto como archivo. `tipo` es su tipo de contenido, por ejemplo "application/json".
export function descargarTexto(nombreArchivo, texto, tipo) {
  const url = URL.createObjectURL(new Blob([texto], { type: tipo }));
  descargarUrl(nombreArchivo, url);
  URL.revokeObjectURL(url);
}
