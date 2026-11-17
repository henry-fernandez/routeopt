// Llamadas a la API del servidor de RouteOpt (docs/IMPLEMENTACION.md, sección 11).

// Error de una llamada a la API. `errores` es la lista de mensajes para mostrar al usuario.
export class ErrorApi extends Error {
  constructor(errores) {
    super(errores.join(" "));
    this.errores = errores;
  }
}

// POST /api/ejecuciones: ejecuta los algoritmos indicados sobre la instancia. Devuelve el cuerpo
// de la respuesta ({instancia, clientes, recomendacion, resultados}) o lanza un ErrorApi.
export async function resolverInstancia(instancia, algoritmos) {
  let respuesta;
  try {
    respuesta = await fetch("/api/ejecuciones", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({ instancia, algoritmos }),
    });
  } catch {
    throw new ErrorApi(["No se pudo conectar con el servidor de RouteOpt. Comprueba que siga en ejecución."]);
  }

  let cuerpo;
  try {
    cuerpo = await respuesta.json();
  } catch {
    throw new ErrorApi([`El servidor respondió con el código ${respuesta.status} y un cuerpo que no es JSON.`]);
  }
  if (!respuesta.ok) {
    // Los errores de la API traen la lista {"errores": [...]}.
    const errores = Array.isArray(cuerpo?.errores) ? cuerpo.errores : [`Error ${respuesta.status} del servidor.`];
    throw new ErrorApi(errores);
  }
  return cuerpo;
}
