#!/bin/sh
set -eu

CC=${CC:-cc}
CFLAGS=${CFLAGS:-}

AR=${AR:-ar}
if ! command -v "$AR" >/dev/null 2>&1; then
    if command -v llvm-ar >/dev/null 2>&1; then
        AR=llvm-ar
    fi
fi

OS=${CI_OS:-}
if [ -z "$OS" ]; then
    UNAME_S=$(uname -s 2>/dev/null || echo unknown)
    case "$UNAME_S" in
        Linux*) OS=lnx ;;
        Darwin*) OS=osx ;;
        MINGW*|MSYS*|CYGWIN*) OS=win ;;
        *) OS="" ;;
    esac
fi

ARCH=$(uname -m 2>/dev/null || echo unknown)

build_static ()
{
    out=$1

    [ ! -f "$out" ] || [ "$out" -nt lib.c ] || return 0

    rm -f lib.o
    "$CC" $CFLAGS -c -o lib.o lib.c
    "$AR" rcs "$out" lib.o
    rm -f lib.o
}

case "$OS" in
    win)
        case "$ARCH" in
            i?86) build_static "lib-windows32.a" ;;
            aarch64|arm64) build_static "lib-windowsarm64.a" ;;
            *) build_static "lib-windows.a" ;;
        esac
        ;;
    osx)
        build_static "liblib-osx.a"
        ;;
    *)
        build_static "liblib-linux.a"
        ;;
esac
