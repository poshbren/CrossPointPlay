#pragma once
#include "SolitaireRound.h"
#include "activities/Activity.h"
#include "components/UiAppHost.h"

class SolitaireActivity final : public Activity, private UiAppHost {
 public:
  SolitaireActivity(GfxRenderer& renderer, MappedInputManager& input);
  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;

 private:
  enum class Source { None, Waste, Column, Foundation };
  struct Selection {
    Source source = Source::None;
    int index = 0;
    int row = 0;
  };
  struct StackLayout {
    int firstY;
    int step;
  };
  void drawBoard(UiScreen& screen);
  void choose(int value, int y);
  void tapColumn(int col, int y);
  void tapFoundation(solitaire::Suit suit);
  solitaire::SolitaireRound round;
  bool saveFailed = false;
  bool loadFailed = false;
  StackLayout stacks[7]{};
  Selection selected;
  enum class Prompt { None, Redeal, Leave, Reset, Complete };
  Prompt prompt = Prompt::None;
  bool invalid = false;
};
