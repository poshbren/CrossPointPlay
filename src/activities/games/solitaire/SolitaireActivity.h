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
    int bottom;
  };
  void drawBoard(UiScreen& screen);
  void choose(int value, int y);
  void tapColumn(int col, int y);
  void tapFoundation(solitaire::Suit suit);
  solitaire::SolitaireRound round;
  bool saveFailed = false;
  bool loadFailed = false;
  StackLayout stacks[7]{};
  // A single-use request. Unsolicited renders always rebuild the whole board.
  struct Repaint {
    bool regional = false;
    int source = -1;
    int destination = -1;
    int bottom = 0;
  } repaint;
  bool boardReady = false;
  int paintsSinceCleanup = 0;
  Selection selected;
  enum class Prompt { None, Redeal, Leave, Reset, Complete };
  Prompt prompt = Prompt::None;
  bool invalid = false;
};
