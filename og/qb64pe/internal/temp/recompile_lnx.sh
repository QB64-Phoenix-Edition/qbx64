#!/bin/sh
Pause()
{
OLDCONFIG=`stty -g`
stty -icanon -echo min 1 time 0
dd count=1 2>/dev/null
stty $OLDCONFIG
}
echo "Recompiling..."
cd ../c
make DEP_CONSOLE_ONLY=y DEP_CONSOLE=y EXE='/tmp/qbtest/circle_test7' "CXXFLAGS_EXTRA=" "CFLAGS_EXTRA=" "CXXLIBS_EXTRA=  " -j"3" OS=lnx
echo "Press ENTER to exit..."
Pause
