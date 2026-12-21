#include "SolitaireActivity.h"

#include <I18n.h>

#include <algorithm>
#include <cstdio>

#include "CardRenderer.h"
#include "MappedInputManager.h"
#include "components/UITheme.h"
#include "fontIds.h"

namespace fui = freeink::ui;
namespace {
using namespace solitaire;
constexpr fui::ActionId ACTION = 1;
enum Control { Back = -6, Stock, Waste, Deal, Cancel, Confirm, FirstColumn, FirstFoundation = 7 };
void label(const GfxRenderer& r, int cx, int cy, const char* text, bool ink = true, bool bold = false) {
  const auto style = bold ? EpdFontFamily::BOLD : EpdFontFamily::REGULAR;
  const int font = bold ? UI_12_FONT_ID : UI_10_FONT_ID;
  r.drawText(font, cx - r.getTextWidth(font, text, style) / 2, cy + (bold ? 9 : 7) - r.getFontAscenderSize(font), text,
             ink, style);
}
}  // namespace

SolitaireActivity::SolitaireActivity(GfxRenderer& r, MappedInputManager& input)
    : Activity("Solitaire", r, input), UiAppHost(r) {}

void SolitaireActivity::onEnter() {
  Activity::onEnter();
  resetUi();
  app.setScreen([](UiScreen& screen, void* user) { static_cast<SolitaireActivity*>(user)->drawBoard(screen); }, this);
  requestUpdate();
}

void SolitaireActivity::tapColumn(int col, int y) {
  const auto stack = stacks[col];
  const int last = game.columnSize(col) - 1;
  if (selected.source == Source::None || (selected.source == Source::Column && selected.index == col)) {
    if (last < 0) return;
    const int row = std::min(last, game.hiddenCount(col) + (y - stack.firstY) / stack.step);
    if (selected.source == Source::Column && selected.row == row)
      selected = {};
    else
      selected = {Source::Column, col, row};
    return;
  }
  switch (selected.source) {
    case Source::Column:
      invalid = !game.moveRun(selected.index, selected.row, col);
      break;
    case Source::Waste:
      invalid = !game.wasteToColumn(col);
      break;
    case Source::Foundation:
      invalid = !game.foundationToColumn(static_cast<Suit>(selected.index), col);
      break;
    case Source::None:
      return;
  }
  if (!invalid) selected = {};
}

void SolitaireActivity::tapFoundation(Suit suit) {
  if (selected.source == Source::Column) {
    const Card* card = game.cardAt(selected.index, selected.row);
    invalid = !card || card->suit != suit || selected.row != game.columnSize(selected.index) - 1 ||
              !game.columnToFoundation(selected.index);
  } else if (selected.source == Source::Waste) {
    invalid = game.wasteTop()->suit != suit || !game.wasteToFoundation();
  } else if (game.foundationRank(suit) && !(selected.source == Source::Foundation && selected.index == suit)) {
    selected = {Source::Foundation, suit};
    return;
  }
  if (!invalid) selected = {};
}

void SolitaireActivity::choose(int value, int y) {
  app.clearTapFlash();
  if (value == Back && !confirming) {
    finish();
    return;
  }
  {
    RenderLock lock;
    closeRouting();
    invalid = false;
    if (confirming) {
      if (value == Confirm) {
        game.newGame(++seed);
        selected = {};
      }
      confirming = false;
    } else if (value == Deal) {
      confirming = true;
    } else if (!game.won()) {
      if (value == Stock) {
        game.draw();
        selected = {};
      } else if (value == Waste) {
        if (game.wasteTop()) selected = selected.source == Source::Waste ? Selection{} : Selection{Source::Waste};
      } else if (value >= FirstFoundation) {
        tapFoundation(static_cast<Suit>(value - FirstFoundation));
      } else if (value >= FirstColumn) {
        tapColumn(value, y);
      }
    }
  }
  requestUpdate();
}

void SolitaireActivity::loop() {
  const auto touch = routeTouch(mappedInput);
  if (touch)
    choose(touch.event.value, touch.snap.touchY);
  else if (mappedInput.wasReleased(MappedInputManager::Button::Back))
    choose(Back, 0);
}
void SolitaireActivity::render(RenderLock&&) {
  renderer.clearScreen();
  renderUi();
  renderer.displayBuffer(HalDisplay::FAST_REFRESH);
}

void SolitaireActivity::drawBoard(UiScreen& screen) {
  const Rect area = UITheme::getInstance().getContentArea(renderer);
  const int left = area.x, right = left + area.width, center = left + area.width / 2;
  const int top = area.y, bottom = top + area.height;
  const auto hit = [&](int x, int y, int w, int h, int value) {
    if (confirming && value != Back && value != Confirm && value != Cancel) return;
    screen.frame().hit(
        {static_cast<int16_t>(x), static_cast<int16_t>(y), static_cast<int16_t>(w), static_cast<int16_t>(h)}, ACTION,
        static_cast<int16_t>(value), fui::InputTouch);
  };
  label(renderer, left + 42, top + 21, tr(STR_BACK));
  hit(left, top, 94, 48, Back);
  label(renderer, center, top + 21, tr(STR_SOLITAIRE), true, true);
  if (area.width < 480 || area.height < 708) {
    label(renderer, center, top + area.height / 2, tr(STR_CARD_PORTRAIT));
    return;
  }

  constexpr int gap = 6;
  const int w = (area.width - 6 * gap) / 7;
  const int h = std::min(92, w * 7 / 5);
  const int x0 = left + (area.width - 7 * w - 6 * gap) / 2;
  const auto x = [&](int col) { return x0 + col * (w + gap); };
  const int reserve = top + 50;
  const int board = reserve + h + 18;
  const int footer = bottom - 104;
  char count[12];
  std::snprintf(count, sizeof(count), "%d", game.stockCount());
  label(renderer, right - 40, top + 21, count);
  if (game.stockCount())
    drawBack(renderer, x(0), reserve, w, h);
  else
    drawSpace(renderer, x(0), reserve, w, h);
  if (game.stockCount() || game.wasteCount()) hit(x(0), reserve, w, h, Stock);
  Card focus{};
  if (const Card* card = game.wasteTop()) {
    const bool active = selected.source == Source::Waste;
    if (active) focus = *card;
    drawCard(renderer, x(1), reserve, w, h, *card, active);
    hit(x(1), reserve, w, h, Waste);
  } else
    drawSpace(renderer, x(1), reserve, w, h);
  for (int i = 0; i < 4; ++i) {
    const Suit suit = static_cast<Suit>(i);
    if (const int rank = game.foundationRank(suit)) {
      const bool active = selected.source == Source::Foundation && selected.index == i;
      const Card card{rank, suit};
      if (active) focus = card;
      drawCard(renderer, x(i + 3), reserve, w, h, card, active);
    } else
      drawSpace(renderer, x(i + 3), reserve, w, h, i);
    hit(x(i + 3), reserve, w, h, FirstFoundation + i);
  }
  renderer.fillRect(left, board - 10, area.width, 2);
  // One hit per column keeps even a full tableau within UiAppHost's 24 regions.
  for (int col = 0; col < 7; ++col) {
    const int size = game.columnSize(col);
    const int hidden = game.hiddenCount(col);
    const int gaps = std::max(0, size - hidden - 1);
    const int space = footer - board - h - 3;
    const int hiddenStep = std::clamp((space - 32 * gaps) / std::max(1, hidden), 7, 20);
    int y = board;
    for (int row = 0; row < hidden; ++row) {
      drawBack(renderer, x(col), y, w, h);
      y += hiddenStep;
    }
    const int step = std::min(42, (footer - y - h - 3) / std::max(1, gaps));
    stacks[col] = {y, step};
    hit(x(col), y, w, h + gaps * step, col);
    if (!size) drawSpace(renderer, x(col), y, w, h);
    for (int row = hidden; row < size; ++row) {
      const Card card = *game.cardAt(col, row);
      const bool active = selected.source == Source::Column && selected.index == col && row >= selected.row;
      if (active && row == selected.row) focus = card;
      drawCard(renderer, x(col), y, w, h, card, active);
      y += step;
    }
  }
  renderer.drawLine(left, footer, right - 1, footer);
  const auto button = [&](int cx, int value, const char* text) {
    const int width = area.width / 2 - 16;
    renderer.drawRoundedRect(cx - width / 2, bottom - 52, width, 48, 2, 6, true);
    label(renderer, cx, bottom - 28, text);
    hit(cx - width / 2, bottom - 52, width, 48, value);
  };
  if (confirming) {
    label(renderer, center, footer + 25, tr(STR_CARD_REDEAL));
    button(left + area.width / 4, Cancel, tr(STR_CANCEL));
    button(right - area.width / 4, Confirm, tr(STR_CONFIRM));
    return;
  }
  if (game.won())
    label(renderer, center, footer + 25, tr(STR_CARD_WIN), true, true);
  else if (invalid)
    label(renderer, center, footer + 25, tr(STR_CARD_ILLEGAL));
  else if (focus.rank) {
    const char* suits[] = {tr(STR_CARD_SPADES), tr(STR_CARD_HEARTS), tr(STR_CARD_CLUBS), tr(STR_CARD_DIAMONDS)};
    char name[64];
    std::snprintf(name, sizeof(name), "%s  /  %s", rankLabel(focus.rank), suits[focus.suit]);
    label(renderer, center, footer + 25, name, true, true);
  } else if (!game.stockCount() && game.wasteCount())
    label(renderer, center, footer + 25, tr(STR_CARD_RECYCLE));
  else
    label(renderer, center, footer + 25, tr(STR_CARD_INSPECT));
  button(center, Deal, tr(STR_CARD_DEAL));
}
