#include "GamesActivity.h"

#include <I18n.h>

#include <iterator>
#include <memory>
#include <utility>

#include "GameIcons.h"
#include "activities/util/DetailsActivity.h"
#include "blackjack/BlackjackActivity.h"
#include "components/UITheme.h"
#include "solitaire/SolitaireActivity.h"
#include "sudoku/SudokuActivity.h"

namespace fui = freeink::ui;

namespace {
struct Game {
  StrId title;
  StrId subtitle;
  StrId objective;
  const game_icons::Mask& icon;
};

#if defined(FREEINK_DEVICE_EEGO_A4)
constexpr int playableGames = 3;
#else
constexpr int playableGames = 1;
#endif
constexpr Game games[] = {
    {StrId::STR_SOLITAIRE, StrId::STR_GAMES_KLONDIKE, StrId::STR_GAMES_CARDS_GOAL, game_icons::solitaire},
    {StrId::STR_GAMES_SUDOKU, StrId::STR_GAMES_NUMBERS, StrId::STR_GAMES_SUDOKU_GOAL, game_icons::sudoku},
    {StrId::STR_BJ_TITLE, StrId::STR_BJ_SUB, StrId::STR_BJ_RULES, game_icons::blackjack},
};
}  // namespace

GamesActivity::GamesActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
    : UiListActivity("Games", renderer, mappedInput) {
  static_assert(std::size(games) == GAME_COUNT);
  for (int i = 0; i < GAME_COUNT; ++i) {
    rows[i].label = I18N.get(games[i].title);
    rows[i].subtitle = I18N.get(games[i].subtitle);
    rows[i].value = i < playableGames ? tr(STR_CARD_PLAY) : tr(STR_GAMES_PREVIEW);
    rows[i].icon = {games[i].icon.bits, 32, 32, fui::BitmapFormat::Mask1};
    rows[i].actionValue = i;
  }
  rows[GAME_COUNT].label = tr(STR_BACK);
  rows[GAME_COUNT].actionValue = GAME_COUNT;
}

const char* GamesActivity::headerTitle() const { return tr(STR_GAMES); }

void GamesActivity::activateIndex(int index) {
  app.clearTapFlash();
  if (index == GAME_COUNT) {
    finish();
    return;
  }
  if (index < 0 || index >= GAME_COUNT) return;
  nav.selected = index;

  if (index == 0) {
    activityManager.pushActivity(std::make_unique<SolitaireActivity>(renderer, mappedInput));
    return;
  }

  if (playableGames > 1 && index == 1) {
    activityManager.pushActivity(std::make_unique<SudokuActivity>(renderer, mappedInput));
    return;
  }

  if (index == 2 && index < playableGames) {
    activityManager.pushActivity(std::make_unique<BlackjackActivity>(renderer, mappedInput));
    return;
  }
  DetailsSpec preview;
  preview.header = tr(STR_GAMES);
  preview.title = rows[index].label;
  preview.author = rows[index].subtitle;
  preview.metadata = I18N.get(games[index].objective);
  preview.status = tr(STR_GAMES_PREVIEW_ONLY);
  preview.actionLabel = tr(STR_BACK);
  activityManager.pushActivity(std::make_unique<DetailsActivity>(renderer, mappedInput, std::move(preview)));
}

void GamesActivity::buildScreen(UiScreen& screen) {
  const auto& metrics = UITheme::getInstance().getMetrics();
  const Rect safe = UITheme::getInstance().getScreenSafeArea(renderer, true, false);
  screen.setContentMarginFromScreen(fui::Insets{
      static_cast<int16_t>(safe.y + metrics.topPadding + metrics.headerHeight),
      static_cast<int16_t>(renderer.getScreenWidth() - safe.x - safe.width),
      static_cast<int16_t>(renderer.getScreenHeight() - safe.y - safe.height), static_cast<int16_t>(safe.x)});
  screen.spacer(static_cast<int16_t>(metrics.verticalSpacing));

  fui::ListProps props;
  props.items = rows;
  props.count = ROW_COUNT;
  props.action = ACTION_ROW;
  props.inputMask = fui::InputTouch;
  props.subtitleText = screen.theme().smallText;
  props.subtitleText.maxLines = 2;
  syncListViewport(screen, props);
  screen.list(props);
}
