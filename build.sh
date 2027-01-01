#!/bin/sh
set -eu
C=x86_64-w64-mingw32
resource(){
$C-windres --preprocessor=$C-cpp-posix -DRC_INVOKED "$1.rc" -O coff -o "$1.o"
}
build(){
$C-g++-posix -std=c++17 -Os -Wall -municode -DUNICODE -D_UNICODE -mwindows -Wl,--no-insert-timestamp -static -s "$1.cpp" "$2.o" -o "$3.exe" -lole32 -luuid -lgdi32 -lcomdlg32 -lshell32 -ladvapi32 -lcomctl32 -lbthprops -lwinhttp -lbcrypt -lpowrprof -ldxva2 -lxinput9_1_0 -loleaut32 -lshlwapi -lgdiplus -lversion -lrstrtmgr -ldwmapi -luxtheme -lpsapi -lruntimeobject
}
resource ui
build core ui DisplayProfileMAX
build editor ui DisplayProfileMAX.UI
resource setup
build setup setup DisplayProfileMAXSetup
