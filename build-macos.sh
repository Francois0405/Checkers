#!/usr/bin/env bash
# macOS: configura, compila, (opcionalment prova) i executa Checkers.
#
#   ./build-macos.sh                  # debug: compila i executa el joc
#   ./build-macos.sh release          # release
#   ./build-macos.sh --test           # executa tests abans d'iniciar el joc
#   ./build-macos.sh --no-run         # nomes compila
#   ./build-macos.sh --clean          # esborra build/<preset> abans de compilar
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
preset="macos-$mode"

if ! command -v brew >/dev/null 2>&1; then
  echo "Cal Homebrew (https://brew.sh) per instal-lar les dependencies." >&2; exit 1
fi
if ! xcode-select -p >/dev/null 2>&1; then
  echo "Falten les eines de compilacio: executa 'xcode-select --install'." >&2; exit 1
fi
# Instal-la nomes el que falti
for pkg in cmake ninja pkg-config sdl2 sdl2_image sdl2_ttf libpng; do
  brew list --formula "$pkg" >/dev/null 2>&1 || { echo "Instal-lant $pkg (brew)..."; brew install "$pkg"; }
done
export PKG_CONFIG_PATH="$(brew --prefix)/lib/pkgconfig:$(brew --prefix)/share/pkgconfig:${PKG_CONFIG_PATH:-}"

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
