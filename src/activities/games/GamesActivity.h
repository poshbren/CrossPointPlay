#pragma once

#include "activities/UiListActivity.h"

class GamesActivity final : public UiListActivity {
 public:
  GamesActivity(GfxRenderer& renderer, MappedInputManager& mappedInput);

 private:
  static constexpr int GAME_COUNT = 3;
  static constexpr int ROW_COUNT = GAME_COUNT + 1;  // Last row returns to Home.
  freeink::ui::ListItem rows[ROW_COUNT]{};

  int listCount() const override { return ROW_COUNT; }
  const char* headerTitle() const override;
  void buildScreen(UiScreen& screen) override;
  void activateIndex(int index) override;
};
