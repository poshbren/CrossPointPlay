#pragma once
#include "SolitaireGame.h"

namespace solitaire {
namespace detail {
constexpr int Header = 11, End = Header + 9 * SolitaireGame::Snapshot{}.size();
using Record = std::array<uint8_t, End + 4>;
}  // namespace detail
// The current board and up to eight preceding positions, oldest first.
class SolitaireRound {
 public:
  explicit SolitaireRound(uint32_t seed) : game(seed) { positions[0] = game.snapshot(); }
  SolitaireGame game;
  void start(uint32_t seed) {
    game.newGame(seed);
    depth = 0;
    positions[0] = game.snapshot();
  }
  bool record() {
    const auto current = game.snapshot();
    if (positions[depth] == current) return false;
    if (depth == 8) {
      for (int i = 0; i < 8; ++i) positions[i] = positions[i + 1];
    } else
      ++depth;
    positions[depth] = current;
    if (game.won() && game.score() > best) best = game.score();
    return true;
  }
  bool canUndo() const { return depth > 0 && !game.won(); }
  bool undo() {
    if (!canUndo() || !game.restore(positions[depth - 1])) return false;
    --depth;
    return true;
  }
  int highScore() const { return best; }
  bool hasSave() const { return active >= 0; }
  bool load();
  bool save();

 private:
  std::array<SolitaireGame::Snapshot, 9> positions{};
  // Reuse the I/O buffer for both slots, off the loop task stack.
  detail::Record data{};
  bool replacing = false;
  int depth = 0;
  int best = 0;
  uint32_t generation = 0;
  int active = -1;
};
}  // namespace solitaire
