# Instrucciones para asistentes

MKV Extractor: extractor de pistas, capítulos y etiquetas de archivos Matroska, en
C++ y Qt 6. La estructura del código y los criterios de diseño constan en
[README.md](README.md).

## Pruebas

Antes de cada commit que cambie el código o las pruebas:

```bash
cmake -B build -DMKV_EXTRACTOR_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

## Documentación

Un cambio visible para el usuario no está terminado hasta revisar cada fila.

| Documento | Apartados |
| --- | --- |
| `README.md` | Presentación, «Funciones», tabla de componentes e «Instalación» |
| `AYUDA.md` | Tabla inicial y apartado correspondiente |
| `CHANGELOG.md` | «Posterior a X.Y.Z» |
| `INSTALACION.md` | Instalación, actualización y desinstalación |

## Versiones

- El número cambia en `CMakeLists.txt`.
- En `CHANGELOG.md`, «Posterior a X.Y.Z» pasa a ser la versión nueva, con
  «Mejoras» y «Correcciones».
- La documentación se completa antes de crear la etiqueta anotada `vX.Y.Z`.

## Repositorio

El contenido es público: sin nombres de equipos, direcciones de la red local ni
datos personales.
