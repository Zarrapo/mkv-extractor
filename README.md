<h1 align="center">MKV Extractor</h1>

<p align="center">Extracción de pistas, capítulos y etiquetas de archivos Matroska en Linux.</p>

- Lista de pistas, capítulos y etiquetas de archivos MKV y WebM.
- Extracción a la carpeta del archivo o a otra, con o sin sobrescritura.
- Los archivos anteriores se conservan si la extracción falla.
- Integración en el menú de aplicaciones y en el menú contextual de Dolphin.
- «Acerca de» con `F1`: versión, ayuda, licencia y repositorio.
- Probado en Fedora con KDE.
- Licencia [MIT](LICENSE).

## Instalación

Fedora, openSUSE Tumbleweed, Debian y distribuciones basadas en Ubuntu, con `git`:

```bash
git clone https://github.com/Zarrapo/mkv-extractor.git
cd mkv-extractor
./instalar.sh
```

Actualización y desinstalación: [INSTALACION.md](INSTALACION.md).
Uso de la aplicación: [AYUDA.md](AYUDA.md).

## Funciones

- **Elementos:** `mkvmerge` identifica las pistas, los capítulos y las etiquetas. Las
  etiquetas técnicas de estadísticas no se ofrecen. Ningún elemento aparece marcado,
  y el resaltado de cada fila y su casilla representan la misma selección.
- **Nombres:** cada pista usa el ID de MKVToolNix, que empieza en 0; el audio incluye
  además su retardo. Los capítulos y las etiquetas se guardan como
  `<nombre>_chapters.xml` y `<nombre>_tags.xml`.
- **Destino:** por defecto, la carpeta del archivo, con sobrescritura. Sin
  sobrescritura se añade un sufijo numérico.
- **Advertencias:** si `mkvextract` termina con advertencias, los archivos se pueden
  descartar, opción predeterminada, o guardar.
- **Errores y registro:** «Detalles…» y «Copiar» en los diálogos, y «Ver registro…»
  para los mensajes de la última extracción. No se crean archivos de registro.

```bash
mkv-extractor video.mkv
```

## Arquitectura

C++17 y Qt 6 Widgets, con las herramientas `mkvmerge` y `mkvextract` de MKVToolNix,
que se ejecutan sin bloquear la ventana.

| Componente | Función |
| --- | --- |
| `src/main.cpp` | Aplicación |
| `instalar.sh`, `datos/` | Compilación, instalación, entrada de menú y menú de Dolphin |
| `recursos/iconos/` | Icono |
| `tests/`, `.github/workflows/` | Pruebas, y su ejecución automática en GitHub |
| `.forgejo/workflows/` | Instalación en los escritorios con ejecutor propio, desde Forgejo |

## Criterios de diseño

La extracción se hace en un directorio temporal dentro de la carpeta de destino. Los
archivos solo se trasladan tras comprobar que `mkvextract` ha terminado y ha creado
los resultados esperados.

## Limitaciones

Las pistas MPEG-4 ASP (`V_MPEG4/ISO/ASP`) se muestran como «no extraíble»:
`mkvextract` no admite su extracción.

## Desarrollo

Las pruebas necesitan además FFmpeg:

```bash
cmake -B build -DMKV_EXTRACTOR_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

## Licencia

[MIT](LICENSE).

## Autoría

Diseñado por Zarrapo y desarrollado con asistentes de IA.
