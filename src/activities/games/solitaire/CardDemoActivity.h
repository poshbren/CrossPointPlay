#pragma once

#include "activities/Activity.h"
#include "components/UiAppHost.h"

class CardDemoActivity final : public Activity, private UiAppHost {
 public:
  CardDemoActivity(GfxRenderer& renderer, MappedInputManager& input);
  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;

 private:
  void drawBoard(UiScreen& screen);
  void choose(int value);
  int scene = 0;
  int selected = -1;
};
