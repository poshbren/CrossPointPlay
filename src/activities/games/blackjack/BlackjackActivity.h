#pragma once
#include "BlackjackGame.h"
#include "activities/Activity.h"
#include "components/UiAppHost.h"

class BlackjackActivity final : public Activity, private UiAppHost {
 public:
  BlackjackActivity(GfxRenderer& r, MappedInputManager& i) : Activity("Blackjack", r, i), UiAppHost(r) {}
  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;

 private:
  blackjack::Game game;
  int paints = 0;
  void draw(UiScreen& screen);
};
