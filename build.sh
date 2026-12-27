#!/bin/sh
# Cross-build for Windows Vista+ with mingw-w64.
set -e
cd "$(dirname "$0")"; mkdir -p dist
for a in x86:i686 x64:x86_64; do
  n=${a%:*}; p=${a#*:}-w64-mingw32
  $p-windres -I src src/app.rc dist/res-$n.o
  $p-gcc -Os -s -Wall -Wextra -Wno-missing-field-initializers -municode -mwindows -static -D__USE_MINGW_ANSI_STDIO=1 \
    -Wl,--major-subsystem-version,6,--minor-subsystem-version,0 \
    src/main.c src/core.c src/fv.c dist/res-$n.o -o dist/frp-config-editor-$n.exe -lcomdlg32 -lgdi32 -lshell32
  rm dist/res-$n.o
done
ls -l dist
