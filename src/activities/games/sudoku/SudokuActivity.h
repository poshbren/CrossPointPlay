#pragma once
#include "SudokuGame.h"
#include "activities/Activity.h"
#include "components/UiAppHost.h"

class SudokuActivity final : public Activity, private UiAppHost {
 public:
  SudokuActivity(GfxRenderer& r, MappedInputManager& i) : Activity("Sudoku", r, i), UiAppHost(r) {}
  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;

 private:
  void draw(UiScreen& screen);
  void load();
  bool save();
  // V1 stores the native A4 layout. Bump the version for field order or meaning changes.
  struct Record {
    uint32_t magic = 0x014b4453, generation = 0;
    sudoku::Game game{};
    uint32_t checksum = 0;
    uint32_t digest() const;
  } current, scratch;
  int slot = -1, paints = 0;
  bool leaveWarning = false, choosing = true, started = false, damaged = false, failed = false;
  const char* notice = nullptr;
};
