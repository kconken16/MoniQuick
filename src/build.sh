#!/bin/bash
# Compila MoniQuick.exe (y una version de prueba con monitores simulados) desde Linux con mingw-w64
set -e; cd "$(dirname "$0")"
x86_64-w64-mingw32-windres app.rc -O coff -o app.res
CXX=$(command -v x86_64-w64-mingw32-g++-posix || command -v x86_64-w64-mingw32-g++)      # Debian y Ubuntu usan el sufijo -posix; Arch no
F="-std=c++17 -O2 -s -municode -mwindows -static -DUNICODE -D_UNICODE -D_WIN32_WINNT=0x0A00 -Wall -Wno-missing-field-initializers -Wno-misleading-indentation -Wno-cast-function-type"
L="-lgdiplus -ldwmapi -ldxva2 -lcomctl32 -lcomdlg32 -lshell32 -lole32 -lgdi32 -luser32 -ladvapi32 -luuid -lwinhttp -lbcrypt -lversion"
$CXX $F main.cpp app.res -o MoniQuick.exe $L
[ "$1" = demo ] && $CXX $F -DDEMO main.cpp app.res -o Demo.exe $L
true
