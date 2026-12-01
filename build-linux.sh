#!/usr/bin/env bash
# Linux: configura, compila, (opcionalment prova) i executa Checkers.
#
#   ./build-linux.sh                  # debug: compila i executa el joc
#   ./build-linux.sh release          # release
#   ./build-linux.sh --test           # executa tests abans d'iniciar el joc
#   ./build-linux.sh --no-run         # nomes compila
#   ./build-linux.sh --clean          # esborra build/<preset> abans de compilar
set -euo pipefail
cd "$(dirname "$0")"

mode=debug; test=0; run=1; clean=0
for a in "$@"; do
  case "$a" in
    debug|release) mode=$a ;;
    --test) test=1 ;; --no-run) run=0 ;; --clean) clean=1 ;;
    -h|--help) sed -n '2,8p' "$0"; exit 0 ;;
    *) echo "Argument desconegut: $a" >&2; exit 2 ;;
  esac
done
preset="linux-$mode"

need() { command -v "$1" >/dev/null 2>&1; }
missing=()
for t in cmake ninja pkg-config c++; do need "$t" || missing+=("$t"); done
if need pkg-config; then
  for m in sdl2 SDL2_image SDL2_ttf libpng; do pkg-config --exists "$m" || missing+=("lib:$m"); done
fi
if [ ${#missing[@]} -gt 0 ]; then
  echo "Falten dependencies: ${missing[*]}" >&2
  if   need apt-get; then echo "  sudo apt install build-essential cmake ninja-build pkg-config libsdl2-dev libsdl2-image-dev libsdl2-ttf-dev libpng-dev" >&2
  elif need dnf;     then echo "  sudo dnf install gcc-c++ cmake ninja-build pkgconf-pkg-config SDL2-devel SDL2_image-devel SDL2_ttf-devel libpng-devel" >&2
  elif need pacman;  then echo "  sudo pacman -S base-devel cmake ninja pkgconf sdl2 sdl2_image sdl2_ttf libpng" >&2
  fi
  exit 1
fi

[ "$clean" = 1 ] && rm -rf "build/$preset"

echo; echo "=== Configurant ($preset) ==="; cmake --preset "$preset"
echo; echo "=== Compilant ($preset) ===";  cmake --build --preset "$preset"
[ "$test" = 1 ] && { echo; echo "=== Tests ==="; ctest --preset "$preset"; }

exe="build/$preset/bin/Checkers"
echo; echo "Executable: $exe"
if [ "$run" = 1 ]; then
  echo; echo "=== Executant Checkers ==="
  set +e; "$exe"; code=$?; set -e
  echo "Checkers ha acabat amb codi $code."; exit $code
fi
