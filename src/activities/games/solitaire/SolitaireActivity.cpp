#include "SolitaireActivity.h"

#include <I18n.h>
#include <esp_random.h>

#include <algorithm>
#include <cstdio>

#include "CardRenderer.h"
#include "CrossPointSettings.h"
#include "MappedInputManager.h"
#include "components/UITheme.h"
#include "fontIds.h"

namespace fui = freeink::ui;
namespace {
using namespace solitaire;
constexpr fui::ActionId ACTION = 1;
enum Control { Back = -7, Undo, Stock, Waste, Deal, Cancel, Confirm, FirstColumn, FirstFoundation = 7 };
bool fitsBoard(const Rect& area) { return area.width >= 480 && area.height >= 708; }

void label(const GfxRenderer& r, int cx, int cy, const char* text, bool ink = true, bool bold = false) {
  const auto style = bold ? EpdFontFamily::BOLD : EpdFontFamily::REGULAR;
  const int font = bold ? UI_12_FONT_ID : UI_10_FONT_ID;
  r.drawText(font, cx - r.getTextWidth(font, text, style) / 2, cy + (bold ? 9 : 7) - r.getFontAscenderSize(font), text,
             ink, style);
}
}  // namespace

SolitaireActivity::SolitaireActivity(GfxRenderer& r, MappedInputManager& input)
    : Activity("Solitaire", r, input), UiAppHost(r), round(esp_random()) {}

void SolitaireActivity::onEnter() {
  Activity::onEnter();
  resetUi();
  repaint = {};
  boardReady = false;
  paintsSinceCleanup = 0;
  loadFailed = !round.load();
  if (!loadFailed && !round.hasSave()) saveFailed = !round.save();
  if (!loadFailed && round.game.canAutoComplete() && fitsBoard(UITheme::getInstance().getContentArea(renderer)))
    prompt = Prompt::Complete;
  app.setScreen([](UiScreen& screen, void* user) { static_cast<SolitaireActivity*>(user)->drawBoard(screen); }, this);
  requestUpdate();
}

void SolitaireActivity::tapColumn(int col, int y) {
  auto& game = round.game;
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
  auto& game = round.game;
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
  if ((value == Back && prompt == Prompt::None && (!saveFailed || round.save())) ||
      (value == Confirm && prompt == Prompt::Leave)) {
    finish();
    return;
  }
  bool changed = false;
  {
    RenderLock lock;
    auto& game = round.game;
    const bool wasInvalid = invalid;
    invalid = false;
    const int previousScore = game.score();
    const int source = selected.source == Source::Column ? selected.index : -1;
    const bool onBoard = prompt == Prompt::None && !game.won() && !loadFailed;
    const bool wasReady = game.canAutoComplete();
    if (prompt == Prompt::Complete) {
      if (value == Confirm) {
        invalid = !game.autoComplete();
        if (!invalid) changed = round.record();
      }
      prompt = Prompt::None;
    } else if (prompt != Prompt::None) {
      if (value == Confirm) {
        loadFailed = false;
        round.start(esp_random());
        changed = true;
        selected = {};
      }
      prompt = Prompt::None;
    } else if (value == Back) {
      prompt = Prompt::Leave;
    } else if (value == Deal && game.won()) {
      round.start(esp_random());
      changed = true;
    } else if (value == Undo) {
      changed = round.undo();
      selected = {};
    } else if (value == Deal) {
      prompt = loadFailed ? Prompt::Reset : Prompt::Redeal;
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
      // A rejected move preserves the selection. Repeating it leaves the same error visible.
      if (invalid && wasInvalid) return;
      if (!invalid) changed = round.record();
    }
    closeRouting();
    if (changed && !wasReady && game.canAutoComplete()) prompt = Prompt::Complete;
    // Undo may affect any column. Dialogs, wins and score changes also touch the footer.
    repaint = {};
    if (onBoard && boardReady && prompt == Prompt::None && !game.won() && value != Undo &&
        previousScore == game.score()) {
      repaint.regional = true;
      repaint.source = source;
      if (value >= FirstColumn && value < FirstFoundation) repaint.destination = value;
    }
  }
  if (changed) {
    const bool saved = round.save();
    RenderLock lock;
    saveFailed = !saved;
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
  const bool board = !loadFailed && prompt == Prompt::None && !round.game.won() &&
                     renderer.getOrientation() == GfxRenderer::Portrait &&
                     fitsBoard(UITheme::getInstance().getContentArea(renderer));
  // Count actual paints, including windows. A cleanup replaces the scheduled paint.
  const bool cleanup = SETTINGS.refreshFrequency != CrossPointSettings::REFRESH_NEVER &&
                       ++paintsSinceCleanup >= SETTINGS.getRefreshFrequency();
  if (cleanup) paintsSinceCleanup = 0;
  repaint.regional = repaint.regional && board && !cleanup;
  if (!repaint.regional) renderer.clearScreen();
  renderUi();
  if (repaint.regional) {
    LOG_DBG("SOL", "Window %d x %d", renderer.getScreenWidth(), repaint.bottom);
    renderer.displayWindow(0, 0, renderer.getScreenWidth(), repaint.bottom);
  } else {
    // Use the reader cleanup waveform. On the A4 this drives the whole panel.
    if (cleanup) LOG_DBG("SOL", "Periodic cleanup");
    renderer.displayBuffer(cleanup ? HalDisplay::HALF_REFRESH : HalDisplay::FAST_REFRESH);
  }
  boardReady = board;
  repaint = {};
}

void SolitaireActivity::drawBoard(UiScreen& screen) {
  const Rect area = UITheme::getInstance().getContentArea(renderer);
  const int left = area.x, right = left + area.width, center = left + area.width / 2;
  const int top = area.y, bottom = top + area.height;
  const auto hit = [&](int x, int y, int w, int h, int value) {
    if (prompt == Prompt::Complete && value != Back && value != Confirm && value != Cancel) return;
    screen.frame().hit(
        {static_cast<int16_t>(x), static_cast<int16_t>(y), static_cast<int16_t>(w), static_cast<int16_t>(h)}, ACTION,
        static_cast<int16_t>(value), fui::InputTouch);
  };
  constexpr int gap = 6;
  const int w = (area.width - 6 * gap) / 7;
  const int h = std::min(92, w * 7 / 5);
  const int x0 = left + (area.width - 7 * w - 6 * gap) / 2;
  const auto x = [&](int col) { return x0 + col * (w + gap); };
  const int reserve = top + 50;
  const int board = reserve + h + 18;
  const int footer = bottom - 104;
  if (repaint.regional) {
    // Stock, foundations and header can all change on a single tap.
    repaint.bottom = board;
    renderer.fillRect(0, 0, renderer.getScreenWidth(), board, false);
  }
  label(renderer, left + 42, top + 21, tr(STR_BACK));
  hit(left, top, 94, 48, Back);
  const auto& game = round.game;
  const auto button = [&](int cx, int value, const char* text, bool enabled = true) {
    const int width = area.width / 2 - 16;
    if (!repaint.regional) {
      const int inset = (value == Undo || (value == Deal && cx != center)) ? 10 : 0;
      renderer.drawRoundedRect(cx - width / 2 + inset, bottom - 52, width - 2 * inset, 48, 2, 6, true);
      label(renderer, cx, bottom - 28, text);
    }
    if (enabled) hit(cx - width / 2, bottom - 52, width, 48, value);
  };
  if (prompt != Prompt::None && prompt != Prompt::Complete) {
    const char* message = tr(STR_CARD_REDEAL);
    if (prompt == Prompt::Leave) message = tr(STR_CARD_LEAVE);
    if (prompt == Prompt::Reset) message = tr(STR_CARD_RESET);
    label(renderer, center, top + area.height / 2, message, true, true);
    button(left + area.width / 4, Cancel, tr(STR_CANCEL));
    button(right - area.width / 4, Confirm, tr(STR_CONFIRM));
    return;
  }
  if (!fitsBoard(area)) {
    label(renderer, center, top + area.height / 2, tr(STR_CARD_PORTRAIT));
    return;
  }

  if (loadFailed) {
    label(renderer, center, top + area.height / 2, tr(STR_CARD_BAD_SAVE));
    button(center, Deal, tr(STR_CARD_DEAL));
    return;
  }
  const auto scores = [&](int y, bool final) {
    char text[64];
    std::snprintf(text, sizeof(text), "%s  %d", final ? tr(STR_CARD_FINAL) : tr(STR_CARD_SCORE), game.score());
    label(renderer, left + area.width / 4, y, text, true, true);
    std::snprintf(text, sizeof(text), "%s  %d", tr(STR_CARD_HIGH), round.highScore());
    label(renderer, right - area.width / 4, y, text, true, true);
  };
  if (game.won()) {
    label(renderer, center, top + 21, tr(STR_SOLITAIRE), true, true);
    const int cy = top + area.height / 2;
    for (int i = 0; i < 4; ++i)
      drawCard(renderer, center - 150 + 78 * i, cy - 168, 66, 92, {13, static_cast<Suit>(i)}, false);
    renderer.fillRoundedRect(center - 150, cy - 45, 300, 64, 8, Color::Black);
    label(renderer, center, cy - 13, tr(STR_CARD_WIN), false, true);
    scores(cy + 75, true);
    if (saveFailed) label(renderer, center, cy + 136, tr(STR_SAVE_PROGRESS_FAILED));
    button(center, Deal, tr(STR_CARD_DEAL));
    return;
  }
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
  // Empty piles are only touch targets when a card is selected.
  const bool hasSelection = selected.source != Source::None;
  for (int i = 0; i < 4; ++i) {
    const Suit suit = static_cast<Suit>(i);
    const int rank = game.foundationRank(suit);
    if (rank) {
      const bool active = selected.source == Source::Foundation && selected.index == i;
      const Card card{rank, suit};
      if (active) focus = card;
      drawCard(renderer, x(i + 3), reserve, w, h, card, active);
    } else
      drawSpace(renderer, x(i + 3), reserve, w, h, i);
    if (rank || hasSelection) hit(x(i + 3), reserve, w, h, FirstFoundation + i);
  }
  renderer.fillRect(left, board - 10, area.width, 2);
  // One hit per column keeps even a full tableau within UiAppHost's 24 regions.
  for (int col = 0; col < 7; ++col) {
    const int size = game.columnSize(col);
    const int hidden = game.hiddenCount(col);
    const int gaps = std::max(0, size - hidden - 1);
    const int space = footer - board - h - 3;
    const int hiddenStep = std::clamp((space - 32 * gaps) / std::max(1, hidden), 7, 20);
    const int firstY = board + hidden * hiddenStep;
    const int step = std::min(42, (footer - firstY - h - 3) / std::max(1, gaps));
    const int stackBottom = firstY + h + gaps * step;
    // Rebuild every touch target, including the retained columns.
    if (size || hasSelection) hit(x(col), firstY, w, h + gaps * step, col);
    if (repaint.regional) {
      if (col != repaint.source && col != repaint.destination) continue;
      // Erase the previous tail when moving cards off a long stack.
      const int end = std::max(stacks[col].bottom, stackBottom);
      renderer.fillRect(x(col), board, w, end - board, false);
      repaint.bottom = std::max(repaint.bottom, end);
    }
    stacks[col] = {firstY, step, stackBottom};
    int y = board;
    for (int row = 0; row < hidden; ++row) {
      drawBack(renderer, x(col), y, w, h);
      y += hiddenStep;
    }
    if (!size) drawSpace(renderer, x(col), y, w, h);
    for (int row = hidden; row < size; ++row) {
      const Card card = *game.cardAt(col, row);
      const bool active = selected.source == Source::Column && selected.index == col && row >= selected.row;
      if (active && row == selected.row) focus = card;
      drawCard(renderer, x(col), y, w, h, card, active);
      y += step;
    }
  }
  if (!repaint.regional) renderer.drawLine(left, footer, right - 1, footer);
  if (saveFailed)
    label(renderer, center, top + 21, tr(STR_SAVE_PROGRESS_FAILED));
  else if (invalid)
    label(renderer, center, top + 21, tr(STR_CARD_ILLEGAL));
  else if (focus.rank) {
    const char* suits[] = {tr(STR_CARD_SPADES), tr(STR_CARD_HEARTS), tr(STR_CARD_CLUBS), tr(STR_CARD_DIAMONDS)};
    char name[64];
    std::snprintf(name, sizeof(name), "%s  /  %s", rankLabel(focus.rank), suits[focus.suit]);
    label(renderer, center, top + 21, name, true, true);
  } else
    label(renderer, center, top + 21, tr(STR_SOLITAIRE), true, true);
  if (prompt == Prompt::Complete) {
    const int cy = top + area.height / 2;
    renderer.fillRoundedRect(center - 212, cy - 96, 424, 192, 10, Color::White);
    renderer.drawRoundedRect(center - 212, cy - 96, 424, 192, 2, 10, true);
    label(renderer, center, cy - 60, tr(STR_CARD_FLIPPED));
    label(renderer, center, cy - 20, tr(STR_CARD_COMPLETE), true, true);
    const auto option = [&](int cx, int action, const char* text) {
      renderer.drawRoundedRect(cx - 88, cy + 20, 176, 54, 2, 6, true);
      label(renderer, cx, cy + 47, text);
      hit(cx - 88, cy + 20, 176, 54, action);
    };
    option(center - 98, Cancel, tr(STR_NO));
    option(center + 98, Confirm, tr(STR_YES));
    scores(footer + 25, false);
    return;
  }
  if (!repaint.regional) scores(footer + 25, false);
  button(left + area.width / 4, Undo, tr(STR_CARD_UNDO), round.canUndo());
  button(right - area.width / 4, Deal, tr(STR_CARD_DEAL));
}
