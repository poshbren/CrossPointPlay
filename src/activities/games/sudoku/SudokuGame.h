#pragma once
#include <algorithm>
#include <cstdint>
#include <random>

#include "Puzzles.h"

namespace sudoku {
struct Move {
  uint16_t oldNotes;
  uint8_t index, oldValue;
  // A cell has exactly 20 peers, visited in board order.
  uint8_t removed[3];
};
struct Game {
  uint8_t level, selected, pencil, depth;
  uint8_t given[81], value[81];
  uint16_t notes[81];
  Move history[64];

  static bool peer(int i, int j) {
    return i != j && (i / 9 == j / 9 || i % 9 == j % 9 || (i / 27 == j / 27 && i % 9 / 3 == j % 9 / 3));
  }
  bool conflicts(int i, int d) const {
    for (int j = 0; j < 81; j++)
      if (peer(i, j) && value[j] == d) return true;
    return false;
  }
  bool won() const {
    for (int i = 0; i < 81; i++)
      if (!value[i] || conflicts(i, value[i])) return false;
    return true;
  }
  void start(int difficulty, uint32_t seed) {
    *this = {};
    level = difficulty;
    std::minstd_rand rng(seed);
    const char* puzzle = puzzles[level][rng() % 8];
    uint8_t digits[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
    std::shuffle(digits + 1, digits + 10, rng);
    // Shuffle bands and rows within each band, likewise for columns.
    auto axis = [&](int* order) {
      int bands[] = {0, 1, 2};
      std::shuffle(bands, bands + 3, rng);
      for (int k = 0; k < 9; k += 3) {
        for (int t = 0; t < 3; t++) order[k + t] = bands[k / 3] * 3 + t;
        std::shuffle(order + k, order + k + 3, rng);
      }
    };
    int rows[9], cols[9];
    axis(rows);
    axis(cols);
    for (int i = 0; i < 81; i++) given[i] = value[i] = digits[puzzle[9 * rows[i / 9] + cols[i % 9]] - '0'];
    while (given[selected]) ++selected;
  }
  bool edit(int d) {
    int i = selected;
    if (given[i] || d < 0 || d > 9) return false;
    bool mark = pencil && d;
    if (mark && value[i]) return false;
    if (d && conflicts(i, d)) return false;
    if (!mark && value[i] == d && !notes[i]) return false;
    if (depth == 64) {
      std::move(history + 1, history + 64, history);
      --depth;
    }
    Move& m = history[depth++];
    m = {notes[i], selected, value[i], {}};
    if (mark) {
      notes[i] ^= 1u << (d - 1);
      return true;
    }
    value[i] = d;
    notes[i] = 0;
    if (d) {
      int k = 0;
      for (int j = 0; j < 81; j++)
        if (peer(i, j)) {
          if (notes[j] & (1u << (d - 1))) {
            m.removed[k / 8] |= 1u << (k % 8);
            notes[j] &= ~(1u << (d - 1));
          }
          ++k;
        }
    }
    return true;
  }
  bool undo() {
    if (!depth) return false;
    const auto& m = history[--depth];
    selected = m.index;
    int d = value[selected], k = 0;
    if (d)
      for (int j = 0; j < 81; j++)
        if (peer(selected, j)) {
          if (m.removed[k / 8] & (1u << (k % 8))) notes[j] |= 1u << (d - 1);
          ++k;
        }
    value[selected] = m.oldValue;
    notes[selected] = m.oldNotes;
    return true;
  }
  bool valid() const {
    if (level > 2 || selected >= 81 || pencil > 1 || depth > 64) return false;
    for (int i = 0; i < 81; i++)
      if (value[i] > 9 || (given[i] && given[i] != value[i]) || notes[i] > 511 ||
          (value[i] && (notes[i] || conflicts(i, value[i]))))
        return false;
    for (int i = 0; i < depth; i++)
      if (history[i].index >= 81 || history[i].oldValue > 9 || history[i].oldNotes > 511) return false;
    return true;
  }
};
}  // namespace sudoku
