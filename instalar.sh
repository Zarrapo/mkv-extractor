#!/bin/sh
# Instala MKV Extractor para el usuario actual, sin sudo.
#   ./instalar.sh                  instala o actualiza
#   ./instalar.sh --desinstalar    quita la aplicación
set -eu

origen=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
datos=${XDG_DATA_HOME:-$HOME/.local/share}
destino=$datos/mkv-extractor
orden=$HOME/.local/bin/mkv-extractor
menu=$datos/applications/mkv-extractor.desktop
dolphin=$datos/kio/servicemenus/mkv-extractor.desktop
icono=$datos/icons/hicolor/scalable/apps/mkv-extractor.svg

actualizar_menu() {
    command -v update-desktop-database >/dev/null 2>&1 && update-desktop-database "$datos/applications" || true
    command -v kbuildsycoca6 >/dev/null 2>&1 && kbuildsycoca6 >/dev/null 2>&1 || true
}

desinstalar() {
    # El icono solo se borra si es el que instaló MKV Extractor
    if [ -f "$destino/mkv-extractor.svg" ] && cmp -s "$destino/mkv-extractor.svg" "$icono"; then
        rm -f "$icono"
    fi
    rm -rf "$destino"
    rm -f "$orden" "$menu" "$dolphin"
    actualizar_menu
    echo "MKV Extractor desinstalado."
}

herramientas() {
    for programa in cmake make c++ mkvmerge mkvextract; do
        command -v "$programa" >/dev/null 2>&1 || return 1
    done
}

# Los archivos de desarrollo de Qt solo se detectan al configurar
configurar() {
    cmake -S "$origen" -B "$compilacion" -DCMAKE_BUILD_TYPE=Release >"$compilacion/registro" 2>&1
}

instalar_dependencias() {
    if command -v dnf >/dev/null 2>&1; then
        paquetes="dnf install cmake make gcc-c++ qt6-qtbase-devel mkvtoolnix"
    elif command -v apt >/dev/null 2>&1; then
        paquetes="apt install cmake make g++ qt6-base-dev mkvtoolnix"
    elif command -v zypper >/dev/null 2>&1; then
        paquetes="zypper install cmake make gcc-c++ qt6-widgets-devel mkvtoolnix"
    else
        echo "Faltan dependencias: CMake, un compilador C++17, Qt 6 Widgets y MKVToolNix." >&2
        exit 1
    fi
    echo "Faltan dependencias. Se instalan con:"
    echo "  sudo $paquetes"
    respuesta=n
    # Sin terminal donde responder no se instala nada
    if [ -t 0 ]; then
        printf '¿Instalarlas ahora? [S/n] '
        read -r respuesta || respuesta=n
    fi
    case "$respuesta" in
        "" | [sSyY]*) ;;
        *)
            echo "No se ha instalado nada." >&2
            exit 1
            ;;
    esac
    # shellcheck disable=SC2086 # la orden debe separarse en palabras
    if ! sudo $paquetes || ! herramientas; then
        echo "No se han podido instalar las dependencias. MKV Extractor no se ha instalado." >&2
        exit 1
    fi
}

instalar() {
    compilacion=$(mktemp -d "${TMPDIR:-/tmp}/mkv-extractor.XXXXXX")
    trap 'rm -rf "$compilacion"' EXIT
    if ! herramientas || ! configurar; then
        instalar_dependencias
        rm -rf "$compilacion/CMakeCache.txt" "$compilacion/CMakeFiles"
    fi
    echo "Compilando…"
    if ! configurar || ! cmake --build "$compilacion" --parallel >>"$compilacion/registro" 2>&1; then
        cat "$compilacion/registro" >&2
        echo "No se ha podido compilar. MKV Extractor no se ha instalado." >&2
        exit 1
    fi

    mkdir -p "$destino" "$(dirname "$orden")" "$(dirname "$menu")" "$(dirname "$dolphin")" "$(dirname "$icono")"
    # Copia y renombrado, para poder actualizar con la aplicación abierta
    install -m 0755 "$compilacion/mkv-extractor" "$destino/mkv-extractor.nuevo"
    mv -f "$destino/mkv-extractor.nuevo" "$destino/mkv-extractor"
    # Si el usuario ya tiene un icono propio con ese nombre, se respeta
    if [ ! -e "$icono" ] || cmp -s "$destino/mkv-extractor.svg" "$icono"; then
        cp "$origen/recursos/iconos/mkv-extractor.svg" "$icono"
    fi
    cp "$origen/recursos/iconos/mkv-extractor.svg" "$destino/mkv-extractor.svg"
    # Copia del instalador, para poder desinstalar aunque se borre el repositorio
    cp "$origen/instalar.sh" "$destino/instalar.sh"
    chmod +x "$destino/instalar.sh"
    ln -sf "$destino/mkv-extractor" "$orden"

    case "$orden" in
        *" "*) ejecutar="\"$orden\"" ;;
        *) ejecutar=$orden ;;
    esac
    sed "s|^Exec=mkv-extractor |Exec=$ejecutar |" "$origen/datos/mkv-extractor.desktop" >"$menu"
    sed "s|^Exec=mkv-extractor |Exec=$ejecutar |" "$origen/datos/mkv-extractor-dolphin.desktop" >"$dolphin"
    # Dolphin exige permiso de ejecución en los menús contextuales del usuario
    chmod +x "$dolphin"
    actualizar_menu

    echo "MKV Extractor instalado. Está en el menú de aplicaciones y en el menú contextual de Dolphin."
    echo "Para desinstalar: $destino/instalar.sh --desinstalar"
    if [ -e /opt/mkv-extractor ]; then
        echo "Queda una instalación anterior sin uso. Se elimina con: sudo rm -rf /opt/mkv-extractor"
    fi
}

case "${1:-}" in
    "") instalar ;;
    --desinstalar) desinstalar ;;
    *) echo "Uso: $0 [--desinstalar]" >&2; exit 2 ;;
esac
