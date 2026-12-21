#pragma once

#include <GfxRenderer.h>

namespace solitaire {
enum Suit { Spades, Hearts, Clubs, Diamonds };
struct Card {
  int rank;  // Ace = 1, king = 13
  Suit suit;
};

const char* rankLabel(int rank);
void drawCard(const GfxRenderer& r, int x, int y, int w, int h, Card card, bool selected);
void drawBack(const GfxRenderer& r, int x, int y, int w, int h);
void drawSpace(const GfxRenderer& r, int x, int y, int w, int h, int suit = -1);
}  // namespace solitaire
