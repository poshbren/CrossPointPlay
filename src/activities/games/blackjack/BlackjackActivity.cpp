#include "BlackjackActivity.h"

#include <I18n.h>
#include <esp_random.h>

#include <cstdio>

#include "../solitaire/CardRenderer.h"
#include "CrossPointSettings.h"
#include "MappedInputManager.h"
#include "fontIds.h"

using namespace blackjack;
void BlackjackActivity::onEnter() {
  Activity::onEnter();
  resetUi();
  app.setScreen([](UiScreen& s, void* self) { static_cast<BlackjackActivity*>(self)->draw(s); }, this);
  requestUpdate();
}
void BlackjackActivity::loop() {
  auto touch = routeTouch(mappedInput);
  if (!touch && !mappedInput.wasReleased(MappedInputManager::Button::Back)) return;
  int action = touch ? touch.event.value : Back;
  app.clearTapFlash();
  if (action == Back) {
    finish();
    return;
  }
  {
    RenderLock lock;
    if (!game.act(action, action == Deal ? esp_random() : 1)) return;
  }
  requestUpdate();
}
void BlackjackActivity::render(RenderLock&&) {
  renderer.clearScreen();
  renderUi();
  const bool cleanup =
      SETTINGS.refreshFrequency != CrossPointSettings::REFRESH_NEVER && ++paints >= SETTINGS.getRefreshFrequency();
  if (cleanup) paints = 0;
  renderer.displayBuffer(cleanup ? HalDisplay::HALF_REFRESH : HalDisplay::FAST_REFRESH);
}
void BlackjackActivity::draw(UiScreen& screen) {
  auto& r = renderer;
  const auto& g = game;
  auto hit = [&](int x, int y, int w, int h, int a) {
    screen.frame().hit({int16_t(x), int16_t(y), int16_t(w), int16_t(h)}, 1, int16_t(a), freeink::ui::InputTouch);
  };
  auto label = [&](int x, int y, const char* t, int size = 0, bool bold = false, bool ink = true) {
    int f = size == 2 ? NOTOSANS_16_FONT_ID : size ? UI_12_FONT_ID : UI_10_FONT_ID;
    auto style = bold ? EpdFontFamily::BOLD : EpdFontFamily::REGULAR;
    r.drawText(f, x - r.getTextWidth(f, t, style) / 2,
               y +
                   (size == 2 ? 12
                    : size    ? 9
                              : 7) -
                   r.getFontAscenderSize(f),
               t, ink, style);
  };
  char buf[80];
  label(67, 45, tr(STR_BACK));
  hit(15, 15, 108, 56, Back);
  if (r.getScreenWidth() != 552 || r.getScreenHeight() != 768) {
    label(r.getScreenWidth() / 2, 180, tr(STR_CARD_PORTRAIT));
    return;
  }
  label(276, 45, tr(STR_BJ_TITLE), 1, true);
  snprintf(buf, sizeof buf, "%s %d", tr(STR_BJ_HAND), g.round);
  label(466, 45, buf);
  r.fillRect(33, 79, 486, 2);
  auto hand = [&](const Hand& h, int y, bool dealer) {
    bool hide = dealer && g.phase == Playing;
    if (!h.count)
      snprintf(buf, sizeof buf, "%s", dealer ? tr(STR_BJ_DEALER) : tr(STR_BJ_YOU));
    else
      snprintf(buf, sizeof buf, "%s   %d", dealer ? tr(STR_BJ_DEALER) : tr(STR_BJ_YOU), h.total(hide));
    label(276, y - 34, buf, 1, true);
    int n = std::max(2, h.count);
    int w = n <= 5 ? 94 : 74;
    int height = n <= 5 ? 128 : 102;
    int step = std::min(w + 14, (486 - w) / (n - 1));
    int x = (552 - w - step * (n - 1)) / 2;
    y += (128 - height) / 2;
    for (int i = 0; i < n; i++, x += step) {
      if (!h.count)
        solitaire::drawSpace(r, x, y, w, height);
      else if (hide && i == 1)
        solitaire::drawBack(r, x, y, w, height);
      else
        solitaire::drawCard(r, x, y, w, height, h.cards[i], false);
    }
  };
  hand(g.dealer, 145, true);
  hand(g.player, 396, false);
  static constexpr StrId outcomes[] = {StrId::STR_BJ_DEALER_BUST, StrId::STR_BJ_WIN,     StrId::STR_BJ_PUSH,
                                       StrId::STR_BJ_LOSS,        StrId::STR_BJ_NATURAL, StrId::STR_BJ_DEALER_NATURAL,
                                       StrId::STR_BJ_BUST};
  const char* message = tr(STR_BJ_BET_PROMPT);
  if (g.phase == Playing)
    message = tr(STR_BJ_TURN);
  else if (g.phase == Result || g.phase == Over) {
    const auto* outcome = I18N.get(outcomes[static_cast<int>(g.outcome)]);
    if (g.delta)
      snprintf(buf, sizeof buf, "%s   %c$%d", outcome, g.delta > 0 ? '+' : '-', std::abs(g.delta));
    else
      snprintf(buf, sizeof buf, "%s", outcome);
    message = buf;
  }
  int gap = r.getTextWidth(UI_12_FONT_ID, message, EpdFontFamily::BOLD) / 2 + 18;
  if (gap < 243) {
    r.fillRect(33, 316, 243 - gap, 2);
    r.fillRect(276 + gap, 316, 243 - gap, 2);
  }
  label(276, 316, message, 1, true);
  r.fillRect(33, 563, 486, 2);
  r.fillRect(275, 582, 2, 58);
  for (int i = 0; i < 2; i++) {
    int x = i ? 397 : 155;
    label(x, 591, i ? tr(STR_BJ_BET) : tr(STR_BJ_BALANCE));
    snprintf(buf, sizeof buf, "$%d", i ? g.bet : g.bank);
    label(x, 628, buf, 2, true);
  }
  auto button = [&](int x, int w, const char* name, int a, bool active = false) {
    if (active)
      r.fillRoundedRect(x, 678, w, 62, 7, Color::Black);
    else
      r.drawRoundedRect(x, 678, w, 62, 2, 7, true);
    label(x + w / 2, 709, name, 1, active, !active);
    hit(x, 672, w, 72, a);
  };
  if (g.phase == Betting) {
    button(42, 102, tr(STR_CLEAR_BUTTON), ClearBet);
    button(154, 108, tr(STR_BJ_FIVE), Five);
    button(272, 108, tr(STR_BJ_TEN), Ten);
    button(390, 120, tr(STR_BJ_DEAL), Deal, g.bet > 0);
  } else if (g.phase == Playing) {
    button(42, 227, tr(STR_BJ_HIT), Hit);
    button(283, 227, tr(STR_BJ_STAND), Stand);
  } else if (g.phase == Result)
    button(42, 468, tr(STR_BJ_NEXT), Next, true);
  else {
    label(133, 709, tr(STR_BJ_OVER), 1, true);
    button(232, 278, tr(STR_BJ_NEW), Restart, true);
  }
}
