#pragma once

namespace solitaire {
enum Suit { Spades, Hearts, Clubs, Diamonds };
struct Card {
  int rank;  // Ace = 1, king = 13
  Suit suit;
};
}  // namespace solitaire
