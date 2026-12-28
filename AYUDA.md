# Ayuda de MKV Extractor

## Introducción

Un archivo MKV reúne en uno solo varias piezas: el vídeo, uno o varios audios, los
subtítulos y, a veces, capítulos y etiquetas. Con MKV Extractor puedes sacar las que
quieras a archivos separados. El MKV queda como estaba.

| Para | Cómo | Más |
| --- | --- | --- |
| Abrir un archivo | **Abrir archivo MKV…**, o botón derecho en Dolphin | [Abrir un archivo](#abrir-un-archivo) |
| Elegir lo que quieres sacar | Pulsa cada elemento de la lista | [Lista de elementos](#lista-de-elementos) |
| Sacarlo | **Extraer pistas seleccionadas…** | [Extraer](#extraer) |
| Guardarlo en otra carpeta | Desmarca **Extraer en la misma carpeta** | [Dónde se guarda](#dónde-se-guarda) |
| Saber qué ha pasado | **Ver registro...** | [Avisos y errores](#avisos-y-errores) |
| Ver la versión o abrir esta ayuda | `F1` | [Acerca de](#acerca-de) |

## Abrir un archivo

- **Desde la aplicación:** pulsa **Abrir archivo MKV…** y elige un archivo MKV o WebM.
- **Desde Dolphin:** haz clic derecho sobre el archivo y elige **MKV Extractor**.
- **Desde un terminal:** con la aplicación instalada, escribe `mkv-extractor video.mkv`.

Arriba ves el nombre del archivo y, al situar el puntero sobre él, su carpeta.

## Lista de elementos

Cada línea es una pieza del archivo. Las pistas se muestran así:

`#1 · audio · AC-3 · spa`

| Parte | Significado |
| --- | --- |
| `#1` | Número de la pista. Empiezan en 0 |
| `audio` | Clase: `video`, `audio` o `subtitles` |
| `AC-3` | Formato |
| `spa` | Idioma; `und` si no consta |

Debajo de las pistas aparecen **Capítulos** y **Etiquetas**, si el archivo los tiene, con
el número de registros.

Al principio no hay nada marcado. Pulsa una línea para marcarla y púlsala de nuevo para
desmarcarla; puedes marcar varias. El recuadro y el resaltado indican lo mismo.

Una línea atenuada con **no extraíble** es un vídeo MPEG-4 ASP, habitual en archivos
antiguos: no se puede sacar.

## Extraer

1. Marca los elementos.
2. Pulsa **Extraer pistas seleccionadas…**.
3. Espera a que la barra termine. Un mensaje indica los archivos creados.

Mientras dura la extracción, la ventana no se puede cerrar.

### Dónde se guarda

| Casilla | Marcada, como al abrir | Desmarcada |
| --- | --- | --- |
| **Extraer en la misma carpeta** | Guarda junto al MKV | Pregunta la carpeta cada vez |
| **Sobrescribir archivos existentes** | Sustituye los archivos con el mismo nombre | Añade un número al nombre: `_2`, `_3`… |

### Nombres de los archivos

Si el archivo se llama `video.mkv`:

| Elemento | Nombre |
| --- | --- |
| Vídeo o subtítulos | `video_track3_spa.srt` |
| Audio | `video_track1_spa_DELAY 0ms.ac3` |
| Capítulos | `video_chapters.xml` |
| Etiquetas | `video_tags.xml` |

El final del nombre depende del formato de cada pista. En el audio, `DELAY` indica el
retardo respecto al comienzo, un dato que te pedirán algunos programas al volver a
juntarlo con el vídeo. Algunos subtítulos de imagen (VobSub) van en dos archivos, `.sub`
e `.idx`: consérvalos juntos.

## Avisos y errores

- **Advertencias:** si el archivo original tiene algún daño, los archivos pueden quedar
  incompletos. Puedes **Descartar** lo extraído, que es la opción marcada, o **Guardar**.
- **Error:** si la extracción falla, los archivos que ya tenías se conservan.
- **Detalles...** muestra los mensajes del programa que extrae, y **Copiar** los copia
  para pegarlos donde quieras.
- **Ver registro...** muestra los mensajes de la última extracción. Se pierden al abrir
  otro archivo o cerrar la aplicación.

| Si ves | Qué ocurre |
| --- | --- |
| **No se pudo analizar el archivo MKV** | El archivo no es un MKV o está dañado |
| **No se puede escribir en la carpeta de destino** | No tienes permiso, o el disco es de solo lectura: desmarca **Extraer en la misma carpeta** |
| **No se pudo iniciar mkvmerge** o **mkvextract** | Falta MKVToolNix en el equipo |

## Acerca de

Pulsa `F1` para ver la versión instalada y los enlaces a esta ayuda, a la licencia y al
proyecto. Se abren en el navegador. `Esc` cierra el cuadro.

## ¿Te ha gustado?

Ojalá MKV Extractor te resulte cómodo. Si echas algo en falta, tienes una idea o algo
falla, [cuéntalo aquí](https://github.com/Zarrapo/mkv-extractor/issues).

MKV Extractor es un proyecto libre, con licencia MIT: puedes usarlo, ver cómo está hecho
y adaptarlo a tu gusto. Está alojado en
[GitHub](https://github.com/Zarrapo/mkv-extractor), y si te gusta, puedes
[dejarle una estrella](https://github.com/Zarrapo/mkv-extractor) con el botón **Star**,
arriba a la derecha: ayuda a que otras personas lo encuentren y anima a seguir.
