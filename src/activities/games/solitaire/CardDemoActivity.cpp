#include "CardDemoActivity.h"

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
enum Control { Back = -6, Previous, Next, Deal, Middle, Long };
struct Pile {
  int hidden;
  int shown;
  int firstRank;
  Suit firstSuit;
};

// Fixed layouts for visual testing. Successive cards alternate black and red.
constexpr Pile layouts[3][7] = {
    {{0, 1, 1, Spades}, {1, 1, 10, Hearts}, {2, 1, 7, Clubs}, {3, 1, 12, Diamonds},
     {4, 1, 5, Hearts}, {5, 1, 13, Spades}, {6, 1, 3, Diamonds}},
    {{0, 1, 4, Spades}, {0, 2, 11, Clubs}, {1, 3, 9, Spades}, {2, 4, 13, Diamonds},
     {2, 1, 6, Clubs}, {3, 2, 5, Hearts}, {4, 3, 8, Diamonds}},
    {{0, 0, 0, Spades}, {0, 1, 12, Clubs}, {1, 1, 7, Hearts}, {0, 0, 0, Spades},
     {2, 1, 10, Hearts}, {3, 1, 4, Spades}, {6, 13, 13, Spades}},
};
constexpr Card waste[] = {{11, Clubs}, {3, Diamonds}, {9, Hearts}};

constexpr int cardCount(int scene) {
  int count = 1;  // waste
  for (const auto& pile : layouts[scene]) count += pile.shown;
  return count;
}

// UiAppHost has 24 hit regions. Reserve six for Back, two arrows and three layout buttons.
static_assert(cardCount(0) <= 18 && cardCount(1) <= 18 && cardCount(2) <= 18);

void label(const GfxRenderer& r, int cx, int cy, const char* text, bool ink = true, bool bold = false) {
  const auto style = bold ? EpdFontFamily::BOLD : EpdFontFamily::REGULAR;
  const int font = bold ? UI_12_FONT_ID : UI_10_FONT_ID;
  r.drawText(font, cx - r.getTextWidth(font, text, style) / 2, cy + (bold ? 9 : 7) - r.getFontAscenderSize(font),
             text, ink, style);
}
}  // namespace

CardDemoActivity::CardDemoActivity(GfxRenderer& r, MappedInputManager& input)
    : Activity("CardDemo", r, input), UiAppHost(r) {}

void CardDemoActivity::onEnter() {
  Activity::onEnter();
  resetUi();
  app.on(ACTION, [](const fui::ActionEvent& e, void* user) { static_cast<CardDemoActivity*>(user)->choose(e.value); },
         this);
  app.setScreen([](UiScreen& screen, void* user) { static_cast<CardDemoActivity*>(user)->drawBoard(screen); }, this);
  requestUpdate();
}

void CardDemoActivity::choose(int value) {
  app.clearTapFlash();
  if (value == Back) {
    finish();
    return;
  }
  {
    RenderLock lock;
    const int count = cardCount(scene);
    if (value == Previous || value == Next) {
      selected = selected < 0 ? (value == Next ? 0 : count - 1) : (selected + (value == Next ? 1 : count - 1)) % count;
    } else if (value >= Deal && value <= Long) {
      closeRouting();
      scene = value - Deal;
      selected = -1;
    } else if (value >= 0 && value < count) {
      selected = selected == value ? -1 : value;
    }
  }
  requestUpdate();
}

void CardDemoActivity::loop() {
  using Button = MappedInputManager::Button;
  if (routeTouch(mappedInput)) return;
  if (mappedInput.wasReleased(Button::Back)) choose(Back);
  else if (mappedInput.wasReleased(Button::Up)) choose(Previous);
  else if (mappedInput.wasReleased(Button::Down)) choose(Next);
  else if (mappedInput.wasReleased(Button::Confirm)) choose(Deal + (scene + 1) % 3);
}

void CardDemoActivity::render(RenderLock&&) {
  renderer.clearScreen();
  renderUi();
  renderer.displayBuffer(HalDisplay::FAST_REFRESH);
}

void CardDemoActivity::drawBoard(UiScreen& screen) {
  const Rect area = UITheme::getInstance().getContentArea(renderer);
  const int left = area.x, right = left + area.width, center = left + area.width / 2;
  const int top = area.y, bottom = top + area.height;
  const auto hit = [&](int x, int y, int w, int h, int value) {
    screen.frame().hit({static_cast<int16_t>(x), static_cast<int16_t>(y), static_cast<int16_t>(w),
                        static_cast<int16_t>(h)}, ACTION, static_cast<int16_t>(value), fui::InputTouch);
  };
  label(renderer, left + 42, top + 21, tr(STR_BACK));
  hit(left, top, 94, 48, Back);
  label(renderer, center, top + 21, tr(STR_SOLITAIRE), true, true);
  label(renderer, right - 42, top + 21, tr(STR_CARD_DEMO));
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
  const int footer = bottom - 110;
  drawBack(renderer, x(0), reserve, w, h);
  Card focus = waste[scene];
  drawCard(renderer, x(1), reserve, w, h, focus, selected == 0);
  hit(x(1), reserve, w, h, 0);
  for (int i = 0; i < 4; ++i) {
    if (scene == 1) {
      constexpr int ranks[] = {1, 2, 2, 1};
      drawCard(renderer, x(i + 3), reserve, w, h, {ranks[i], static_cast<Suit>(i)}, false);
    } else {
      drawSpace(renderer, x(i + 3), reserve, w, h, i);
    }
  }
  renderer.fillRect(left, board - 10, area.width, 2);

  int id = 1;
  for (int col = 0; col < 7; ++col) {
    const Pile& pile = layouts[scene][col];
    int y = board;
    if (!pile.shown) drawSpace(renderer, x(col), y, w, h);
    const int hiddenStep = scene == 2 ? 7 : 20;
    for (int j = 0; j < pile.hidden; ++j) {
      drawBack(renderer, x(col), y, w, h);
      y += hiddenStep;
    }
    // Only the gaps between exposed cards shrink. Keep the bottom card full size.
    const int step = std::min(42, (footer - y - h - 3) / std::max(1, pile.shown - 1));
    // A selection extends from the tapped card through the bottom of this column only.
    const int firstFaceUpId = id;
    for (int j = 0; j < pile.shown; ++j, ++id) {
      const Card card{pile.firstRank - j, static_cast<Suit>((pile.firstSuit + j) % 4)};
      if (id == selected) focus = card;
      const bool inRun = selected >= firstFaceUpId && selected <= id;
      drawCard(renderer, x(col), y, w, h, card, inRun);
      hit(x(col), y, w, j + 1 == pile.shown ? h : step, id);
      y += step;
    }
  }

  renderer.drawLine(left, footer, right - 1, footer);
  for (int side : {-1, 1}) {
    const int cx = side < 0 ? left + 35 : right - 35;
    const int cy = footer + 28;
    renderer.drawLine(cx - side * 4, cy - 8, cx + side * 4, cy, 3, true);
    renderer.drawLine(cx + side * 4, cy, cx - side * 4, cy + 8, 3, true);
    hit(cx - 35, footer, 70, 55, side < 0 ? Previous : Next);
  }
  if (selected < 0) {
    label(renderer, center, footer + 28, tr(STR_CARD_INSPECT));
  } else {
    const char* suits[] = {tr(STR_CARD_SPADES), tr(STR_CARD_HEARTS), tr(STR_CARD_CLUBS), tr(STR_CARD_DIAMONDS)};
    char name[64];
    std::snprintf(name, sizeof(name), "%s  /  %s", rankLabel(focus.rank), suits[focus.suit]);
    label(renderer, center, footer + 28, name, true, true);
  }
  const char* tabs[] = {tr(STR_CARD_DEAL), tr(STR_CARD_MIDDLE), tr(STR_CARD_LONG)};
  for (int i = 0; i < 3; ++i) {
    const int tx = left + i * area.width / 3;
    const int width = area.width / 3 - 4;
    if (scene == i) renderer.fillRoundedRect(tx + 2, bottom - 52, width, 48, 6, Color::Black);
    else renderer.drawRoundedRect(tx + 2, bottom - 52, width, 48, 2, 6, true);
    label(renderer, tx + 2 + width / 2, bottom - 28, tabs[i], scene != i);
    hit(tx, bottom - 55, area.width / 3, 55, Deal + i);
  }
}
