#include "CardRenderer.h"

#include <algorithm>
#include <array>
#include <string_view>

#include "fontIds.h"

namespace solitaire {
namespace {
constexpr int faceSuitScale = 2;  // Shared by card faces and empty foundations.

// Pack each 16 x 16 drawing into 32 bytes at compile time.
struct SuitMask {
  uint16_t rows[16]{};
  bool valid = true;

  constexpr explicit SuitMask(std::array<std::string_view, 16> pixels) {
    for (int y = 0; y < 16; ++y) {
      if (pixels[y].size() != 16) {
        valid = false;
        return;
      }
      for (int x = 0; x < 16; ++x) {
        if (pixels[y][x] == '#') {
          rows[y] |= 0x8000 >> x;
        } else if (pixels[y][x] != '.') {
          valid = false;
        }
      }
    }
  }
};

constexpr SuitMask pips[] = {
    // Spades
    SuitMask({
        ".......##.......",
        "......####......",
        ".....######.....",
        "....########....",
        "...##########...",
        "..############..",
        ".##############.",
        "################",
        "################",
        "################",
        ".##############.",
        "..####.##.####..",
        ".......##.......",
        "......####......",
        ".....######.....",
        "....########....",
    }),
    // Hearts
    SuitMask({
        "................",
        "..####....####..",
        ".######..######.",
        "###..######..###",
        "##....####....##",
        "##.....##.....##",
        "##............##",
        "###..........###",
        ".###........###.",
        "..###......###..",
        "...###....###...",
        "....###..###....",
        ".....######.....",
        "......####......",
        ".......##.......",
        "................",
    }),
    // Clubs
    SuitMask({
        "......####......",
        ".....######.....",
        "....########....",
        "....########....",
        "....########....",
        ".....######.....",
        "..###.####.###..",
        ".#####.##.#####.",
        "################",
        "################",
        "################",
        ".#####.##.#####.",
        "..###..##..###..",
        "......####......",
        ".....######.....",
        "....########....",
    }),
    // Diamonds
    SuitMask({
        ".......##.......",
        "......####......",
        ".....######.....",
        "....###..###....",
        "...###....###...",
        "..###......###..",
        ".###........###.",
        "###..........###",
        "###..........###",
        ".###........###.",
        "..###......###..",
        "...###....###...",
        "....###..###....",
        ".....######.....",
        "......####......",
        ".......##.......",
    }),
};
static_assert(pips[Spades].valid && pips[Hearts].valid && pips[Clubs].valid && pips[Diamonds].valid,
              "Each suit needs 16 rows of 16 dots or hashes.");

void pip(const GfxRenderer& r, int cx, int cy, int suit, int scale, bool ink = true) {
  for (int row = 0; row < 16; ++row) {
    for (int col = 0; col < 16; ++col) {
      if (pips[suit].rows[row] & (0x8000 >> col)) {
        r.fillRect(cx + (col - 8) * scale, cy + (row - 8) * scale, scale, scale, ink);
      }
    }
  }
}
}  // namespace

const char* rankLabel(int rank) {
  static constexpr const char* labels[] = {"", "A", "2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K"};
  return labels[rank];
}

void drawCard(const GfxRenderer& r, int x, int y, int w, int h, Card card, bool selected) {
  r.fillRoundedRect(x, y, w, h, 6, selected ? Color::Black : Color::White);
  r.drawRoundedRect(x, y, w, h, 2, 6, !selected);
  const char* label = rankLabel(card.rank);
  const int tw = r.getTextWidth(UI_12_FONT_ID, label, EpdFontFamily::BOLD);
  r.drawText(UI_12_FONT_ID, x + std::max(5, 15 - tw / 2), y + 24 - r.getFontAscenderSize(UI_12_FONT_ID),
             label, !selected, EpdFontFamily::BOLD);
  pip(r, x + w - 15, y + 15, card.suit, 1, !selected);
  pip(r, x + w / 2, y + (h + 24) / 2, card.suit, faceSuitScale, !selected);
}

void drawBack(const GfxRenderer& r, int x, int y, int w, int h) {
  r.fillRoundedRect(x, y, w, h, 6, Color::White);
  r.drawRoundedRect(x, y, w, h, 2, 6, true);
  r.fillRoundedRect(x + 5, y + 5, w - 10, h - 10, 3, Color::Black);

  // One four-point star, low enough to stay hidden on overlapping backs.
  constexpr int halfWidths[] = {13, 10, 7, 5, 4, 3, 2, 2, 2, 1, 1, 1, 1};
  const int cx = x + w / 2;
  const int cy = y + h / 2;
  for (int dy = 0; dy < 13; ++dy) {
    const int radius = halfWidths[dy];
    r.fillRect(cx - radius, cy - dy - 1, radius * 2, 1, false);
    r.fillRect(cx - radius, cy + dy, radius * 2, 1, false);
  }
}

void drawSpace(const GfxRenderer& r, int x, int y, int w, int h, int suit) {
  if (suit >= 0) {
    r.drawRoundedRect(x, y, w, h, 2, 6, true);
    pip(r, x + w / 2, y + h / 2, suit, faceSuitScale);
    return;
  }
  for (int i = 4; i < w - 6; i += 8) {
    r.fillRect(x + i, y, 4, 1);
    r.fillRect(x + i, y + h - 1, 4, 1);
  }
  for (int j = 4; j < h - 6; j += 8) {
    r.fillRect(x, y + j, 1, 4);
    r.fillRect(x + w - 1, y + j, 1, 4);
  }
}
}  // namespace solitaire
