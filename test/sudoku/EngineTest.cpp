#include <cassert>
#include <cstdio>

#include "SudokuGame.h"
using sudoku::Game;
int solve(Game& g, int limit) {
  int best = -1, min = 10;
  for (int i = 0; i < 81; i++)
    if (!g.value[i]) {
      int count = 0;
      for (int d = 1; d <= 9; d++)
        if (!g.conflicts(i, d)) count++;
      if (count < min) {
        best = i;
        min = count;
      }
      if (!min) return 0;
    }
  if (best < 0) return g.won();
  int total = 0;
  for (int d = 1; d <= 9; d++) {
    g.selected = best;
    if (!g.edit(d)) continue;
    total += solve(g, limit - total);
    assert(g.undo());
    if (total >= limit) break;
  }
  return total;
}
int main() {
  for (int l = 0; l < 3; l++)
    for (int i = 0; i < 8; i++) {
      Game g{};
      for (int j = 0; j < 81; j++) g.given[j] = g.value[j] = sudoku::puzzles[l][i][j] - '0';
      assert(g.valid() && solve(g, 2) == 1 && g.depth == 0);
      g.start(l, 100 * i + 3);
      assert(g.valid() && solve(g, 2) == 1);
      for (int j = 0; j < 81; j++)
        if (g.given[j]) {
          g.selected = j;
          assert(!g.edit(0));
          break;
        }
    }
  Game g{};
  g.pencil = 1;
  for (int i = 0; i < 81; i++)
    if (Game::peer(i, 40)) {
      g.selected = i;
      assert(g.edit(5));
    }
  g.selected = 40;
  g.pencil = 0;
  assert(g.edit(5));
  for (auto n : g.notes) assert(!n);
  g.selected = 41;
  assert(!g.edit(5));
  assert(g.undo());
  for (int i = 0; i < 81; i++) assert(g.notes[i] == (Game::peer(i, 40) ? 16 : 0));
  g.pencil = 1;
  for (int i = 0; i < 100; i++) assert(g.edit(4));
  for (int i = 0; i < 64; i++) assert(g.undo());
  assert(!g.undo());
  puts(
      "24 source puzzles and 24 shuffled puzzles solved uniquely. Undo, note pruning, fixed clues, conflicts and win "
      "passed.");
}
