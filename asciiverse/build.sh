#!/bin/sh
# Builds hrd (HuaRongDao) into out/ without autotools: the six sources in
# one compiler run (one process, so no parallel jobs to limit), with
# asciiverse/config.h in place of the config.h configure writes. The
# compiler, flags and curses library come from the environment, so one
# script serves every target (see .github/workflows/release.yml):
#
#   asciiverse/build.sh                                        # Linux
#   LDFLAGS="-static -s" asciiverse/build.sh                   # Alpine, static
#   LIBS=-lncurses CXXFLAGS="-O2 -arch arm64" \
#     LDFLAGS="-arch arm64" asciiverse/build.sh                # macOS
set -eu
cd "$(dirname "$0")/.."
CXX="${CXX:-c++}"
CXXFLAGS="${CXXFLAGS:--O2}"
LDFLAGS="${LDFLAGS:-}"
LIBS="${LIBS:--lncursesw}"
mkdir -p out
rm -f out/hrd out/hrd.exe
if [ -n "${MSYSTEM:-}" ]; then
  # Windows (MSYS2): against PDCurses in the console, linked statically
  # (asciiverse/win-pdcurses.sh); asciiverse/win/sys/mman.h gives the
  # bookmarks their mmap() and fcntl() record locks over the Windows file
  # API, asciiverse/win-compat.h what else MinGW lacks
  sh asciiverse/win-pdcurses.sh
  pdc=$(cygpath -m "$PWD/build/pdcurses"); aw=$(cygpath -m "$PWD/asciiverse")
  $CXX -O2 -DHAVE_CONFIG_H -DPDC_WIDE -DPDC_FORCE_UTF8 -I"$pdc" -I"$aw/win" -Iasciiverse \
    -include "$aw/win-compat.h" -o out/hrd.exe \
    hrd.cc board.cc iface.cc ncurses.cc game.cc bookmark.cc "$pdc/pdcurses.a" -static -s
  cp hrd.6 out/hrd.6
  echo "built hrd.exe"
  exit 0
fi
# shellcheck disable=SC2086
nice -n 10 $CXX $CXXFLAGS -DHAVE_CONFIG_H -Iasciiverse -o out/hrd \
  hrd.cc board.cc iface.cc ncurses.cc game.cc bookmark.cc $LDFLAGS $LIBS
cp hrd.6 out/hrd.6
echo "built hrd"
