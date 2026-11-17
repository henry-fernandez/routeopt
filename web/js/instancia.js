// Instancias del mapa: cómo se nombran las ubicaciones y cómo se convierten desde y hacia el
// formato JSON de RouteOpt (docs/IMPLEMENTACION.md, sección 5).
//
// En la página, una ubicación es {latitud, longitud, nombre}. `nombre` vale null mientras el
// usuario no escriba uno; en ese caso se muestra el nombre por defecto de su posición.

// Longitud máxima del identificador de la instancia, que también es el nombre de su archivo.
const MAX_LONGITUD_ID = 60;

// La posición 0 es el almacén; las demás, los clientes en el orden en que se agregaron.
export function idDeUbicacion(posicion) {
  return posicion === 0 ? "ALM" : `C${posicion}`;
}

export function nombrePorDefecto(posicion) {
  return posicion === 0 ? "Almacén" : `Cliente ${posicion}`;
}

export function nombreDeUbicacion(ubicacion, posicion) {
  return ubicacion.nombre ?? nombrePorDefecto(posicion);
}

// Identificador válido a partir de lo que escribió el usuario: sin espacios en los extremos y solo
// con letras, números, guiones y guiones bajos, para que sirva también como nombre de archivo.
export function normalizarId(texto) {
  const id = texto
    .trim()
    .replace(/\s+/g, "_")
    .replace(/[^\p{L}\p{N}_-]/gu, "")
    .slice(0, MAX_LONGITUD_ID);
  return id === "" ? "mapa" : id;
}

// Instancia en el formato de entrada de RouteOpt. No lleva matriz: el servidor calcula las
// distancias en línea recta a partir de las coordenadas (x es la longitud e y la latitud).
export function crearInstancia(id, ubicaciones) {
  return {
    id,
    unidadDistancia: "metros",
    tipoCoordenadas: "geograficas",
    ubicaciones: ubicaciones.map((ubicacion, posicion) => ({
      id: idDeUbicacion(posicion),
      nombre: nombreDeUbicacion(ubicacion, posicion),
      coordenadas: { x: ubicacion.longitud, y: ubicacion.latitud },
    })),
  };
}

// Texto del archivo que se guarda: JSON con sangría de 2 espacios, como los que escribe routeopt.
export function instanciaComoTexto(id, ubicaciones) {
  return `${JSON.stringify(crearInstancia(id, ubicaciones), null, 2)}\n`;
}

function esNumero(valor) {
  return typeof valor === "number" && Number.isFinite(valor);
}

// Lee el texto de un archivo de instancia. Devuelve {id, ubicaciones, avisos}; si el archivo no
// sirve para el mapa, lanza un Error con el motivo.
//
// Solo comprueba lo que la página necesita para mostrar los puntos. La validación completa la
// hace el servidor al resolver.
export function leerInstancia(texto) {
  let datos;
  try {
    datos = JSON.parse(texto);
  } catch {
    throw new Error("El archivo no contiene JSON válido.");
  }
  if (typeof datos !== "object" || datos === null || !Array.isArray(datos.ubicaciones)) {
    throw new Error("El archivo no es una instancia de RouteOpt: falta la lista 'ubicaciones'.");
  }
  if (datos.tipoCoordenadas !== "geograficas") {
    throw new Error(
      "El mapa solo muestra instancias con coordenadas geográficas (tipoCoordenadas = 'geograficas'). " +
        "Las demás se resuelven con routeopt resolver.",
    );
  }

  const ubicaciones = datos.ubicaciones.map((elemento, posicion) => {
    const coordenadas = elemento?.coordenadas;
    if (!coordenadas || !esNumero(coordenadas.x) || !esNumero(coordenadas.y)) {
      throw new Error(`La ubicación en la posición ${posicion} no tiene coordenadas {x, y}.`);
    }
    if (coordenadas.y < -90 || coordenadas.y > 90 || coordenadas.x < -180 || coordenadas.x > 180) {
      throw new Error(`La ubicación en la posición ${posicion} tiene coordenadas fuera de rango.`);
    }
    // Un nombre igual al que se pondría por defecto no cuenta como escrito por el usuario.
    const nombre = typeof elemento.nombre === "string" ? elemento.nombre.trim() : "";
    return {
      latitud: coordenadas.y,
      longitud: coordenadas.x,
      nombre: nombre === "" || nombre === nombrePorDefecto(posicion) ? null : nombre,
    };
  });
  if (ubicaciones.length === 0) {
    throw new Error("La instancia no tiene ubicaciones.");
  }

  const avisos = [];
  if (datos.matrizDistancias !== undefined) {
    avisos.push("Se ignoró la matriz de distancias del archivo: el mapa usa distancias en línea recta.");
  }
  if (datos.unidadDistancia !== "metros") {
    avisos.push("El mapa calcula las distancias en metros; se ignoró la unidad del archivo.");
  }
  return { id: normalizarId(typeof datos.id === "string" ? datos.id : ""), ubicaciones, avisos };
}
