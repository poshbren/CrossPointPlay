#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
src=src/activities/games/solitaire
case "${1:-test}" in
  test) main=EngineTest ;;
  play) main=Play ;;
  *) echo "Use sh test/solitaire/run.sh [test|play]" >&2; exit 2 ;;
esac
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -I"$src" "$src/SolitaireGame.cpp" "test/solitaire/$main.cpp" -o "$tmp/tests"
"$tmp/tests"
