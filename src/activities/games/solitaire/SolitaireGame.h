#pragma once

#include <array>
#include <cstdint>

#include "Card.h"

namespace solitaire {
// Draw-one Klondike. Column and row indexes start at zero. Row zero is nearest the top of the screen.
class SolitaireGame {
 public:
  using Deck = std::array<Card, 52>;
  explicit SolitaireGame(uint32_t seed) { newGame(seed); }
  void newGame(uint32_t seed);
  // First 28 cards in round-by-round deal order, followed by 24 draws. Invalid decks leave play unchanged.
  bool deal(const Deck& deck);

  int columnSize(int col) const;
  int hiddenCount(int col) const;
  const Card* cardAt(int col, int row) const;
  int stockCount() const { return remaining - drawn; }
  int wasteCount() const { return drawn; }
  const Card* wasteTop() const { return drawn ? &stock[drawn - 1] : nullptr; }
  int foundationRank(Suit suit) const;
  bool won() const;
  bool canAutoComplete() const;
  bool autoComplete();
  int score() const;
  // Explicit byte layout for undo and save files. No pointers, padding or native integers.
  using Snapshot = std::array<uint8_t, 74>;
  Snapshot snapshot() const;
  static bool valid(const Snapshot& state);
  bool restore(const Snapshot& state);

  // One tap draws one card, or recycles an exhausted pile without drawing.
  bool draw();
  bool moveRun(int source, int firstRow, int destination);
  bool wasteToColumn(int destination);
  bool wasteToFoundation();
  bool columnToFoundation(int source);
  bool foundationToColumn(Suit suit, int destination);

 private:
  // At most six hidden cards plus a descending run from king to ace.
  struct Column {
    std::array<Card, 19> cards{};
    int size = 0;
    int hidden = 0;
    void truncate(int length);
  };
  std::array<Column, 7> columns{};
  // The first drawn entries form the waste. The next stock card is stock[drawn].
  std::array<Card, 24> stock{};
  int remaining = 0;
  int drawn = 0;
  int actions = 0;
  void countAction();
  std::array<int, 4> foundations{};

  template <typename CardAt>
  void distribute(CardAt cardAtIndex);
  bool accepts(int destination, Card card, int count) const;
  bool promote(Card card);
  void removeWaste();
};
}  // namespace solitaire
