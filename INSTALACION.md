# Instalación de MKV Extractor

MKV Extractor, extractor de pistas, capítulos y etiquetas de archivos Matroska, en
Fedora, openSUSE Tumbleweed, Debian y distribuciones basadas en Ubuntu. La
instalación es para el usuario actual, sin `sudo`.

## Instalar

`git` es el único requisito previo. La descarga crea la carpeta `mkv-extractor` en la
carpeta actual:

```bash
git clone https://github.com/Zarrapo/mkv-extractor.git
```

```bash
cd mkv-extractor
```

```bash
./instalar.sh
```

Si faltan CMake, el compilador, Qt 6 o MKVToolNix, el instalador pregunta
`¿Instalarlas ahora? [S/n]`. Usa `sudo`, y `dnf`, `apt` o `zypper` piden después su
propia confirmación.

El resultado es MKV Extractor en el menú de aplicaciones y en el menú contextual de
Dolphin, y la orden `~/.local/bin/mkv-extractor`.

## Actualizar

Desde la carpeta `mkv-extractor`:

```bash
git pull
```

```bash
./instalar.sh
```

## Desinstalar

```bash
~/.local/share/mkv-extractor/instalar.sh --desinstalar
```

## Incidencias

| Síntoma | Causa o solución |
| --- | --- |
| `No se han podido instalar las dependencias` | El error de `dnf`, `apt` o `zypper` indica la causa |
| No aparece en el menú, o `mkv-extractor: orden no encontrada` | La sesión no ha recargado el menú o la ruta `~/.local/bin`; se resuelve al iniciarla de nuevo |
