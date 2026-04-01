#!/bin/sh
set -eu

CC=${CC:-cc}
CFLAGS=${CFLAGS:-}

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

build_dll ()
{
    base=$1
    out="$base.dll"

    [ ! -f "$out" ] || [ "$out" -nt lib.c ] || return 0
    "$CC" $CFLAGS -shared -o "$out" lib.c
}

build_unix_shared ()
{
    base=$1
    ext=$2
    out="lib${base}.${ext}"

    [ ! -f "$out" ] || [ "$out" -nt lib.c ] || return 0

    if [ "$ext" = "dylib" ]; then
        "$CC" $CFLAGS -dynamiclib -o "$out" lib.c
    else
        "$CC" $CFLAGS -fPIC -shared -o "$out" lib.c
    fi
}

case "$OS" in
    win)
        build_dll lib
        build_dll lib32
        build_dll libarm64
        ;;
    osx)
        build_unix_shared lib dylib
        ;;
    *)
        build_unix_shared lib so

        # The stripped test expects a linux .so with only a dynamic symbol table.
        if [ -f liblib.so ]; then
            cp liblib.so liblibstripped.so
            if command -v strip >/dev/null 2>&1; then
                strip --strip-unneeded liblibstripped.so 2>/dev/null || strip -s liblibstripped.so 2>/dev/null || true
            fi
        fi
        ;;
esac
