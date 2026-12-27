#include "SudokuActivity.h"

#include <HalStorage.h>
#include <I18n.h>
#include <esp_random.h>

#include "CrossPointSettings.h"
#include "MappedInputManager.h"
#include "fontIds.h"

namespace {
constexpr const char* paths[] = {"/.crosspoint/sudoku-v1-a.bin", "/.crosspoint/sudoku-v1-b.bin"};
constexpr StrId levels[] = {StrId::STR_SUDOKU_EASY, StrId::STR_SUDOKU_MEDIUM, StrId::STR_SUDOKU_HARD};
enum Control { Back = 1, Board, Pad, Undo, Erase, Notes, NewGame, Easy, Medium, Hard, Cancel };
constexpr int gridLeft = 33, gridTop = 80, s = 54;
}  // namespace
uint32_t SudokuActivity::Record::digest() const {
  static_assert(sizeof(Record) == 852, "Update the Sudoku save version if the layout changes");
  auto bytes = reinterpret_cast<const uint8_t*>(this);
  uint32_t hash = 2166136261u;
  for (size_t i = 0; i < offsetof(Record, checksum); i++) hash = (hash ^ bytes[i]) * 16777619u;
  return hash;
}
void SudokuActivity::load() {
  for (int i = 0; i < 2; i++) {
    if (!Storage.exists(paths[i])) continue;
    damaged = true;
    HalFile file;
    if (!Storage.openFileForRead("SDK", paths[i], file)) continue;
    bool ok = file.size() == sizeof scratch &&
              file.read(reinterpret_cast<uint8_t*>(&scratch), sizeof scratch) == sizeof scratch;
    if (!file.close() || !ok || scratch.magic != current.magic || scratch.digest() != scratch.checksum ||
        !scratch.game.valid())
      continue;
    if (slot < 0 || int32_t(scratch.generation - current.generation) > 0) {
      current = scratch;
      slot = i;
    }
  }
  started = slot >= 0;
  choosing = !started;
  damaged = damaged && !started;
}
bool SudokuActivity::save() {
  if (!Storage.exists("/.crosspoint") && !Storage.mkdir("/.crosspoint")) return false;
  int next = slot == 0 ? 1 : 0;
  HalFile file;
  if (!Storage.openFileForWrite("SDK", paths[next], file)) return false;
  ++current.generation;
  current.checksum = current.digest();
  bool ok = file.write(reinterpret_cast<const uint8_t*>(&current), sizeof current) == sizeof current;
  if (!file.close() || !ok) return false;
  // After resetting unreadable saves, a recovered older slot could outrank generation one.
  if (damaged && Storage.exists(paths[1]) && !Storage.remove(paths[1])) return false;
  damaged = false;
  slot = next;
  return true;
}
void SudokuActivity::onEnter() {
  Activity::onEnter();
  resetUi();
  load();
  app.setScreen([](UiScreen& screen, void* user) { static_cast<SudokuActivity*>(user)->draw(screen); }, this);
  requestUpdate();
}
void SudokuActivity::loop() {
  auto touch = routeTouch(mappedInput);
  if (!touch && !mappedInput.wasReleased(MappedInputManager::Button::Back)) return;
  int action = touch ? touch.event.value : Back;
  app.clearTapFlash();
  auto& g = current.game;
  if (action == Back && (!choosing || !started)) {
    if (started && (failed || current.digest() != current.checksum) && !save() && !leaveWarning) {
      RenderLock lock;
      failed = true;
      leaveWarning = true;
      requestUpdate();
      return;
    }
    finish();
    return;
  }
  {
    RenderLock lock;
    leaveWarning = false;
    notice = nullptr;
    bool changed = false;
    if (choosing) {
      if ((action == Cancel || action == Back) && started)
        choosing = false;
      else if (action >= Easy && action <= Hard) {
        g.start(action - Easy, esp_random());
        started = true;
        choosing = false;
        changed = true;
      } else
        return;
    } else if (action == NewGame)
      choosing = true;
    else if (g.won())
      return;
    else if (action == Board) {
      int x = touch.snap.touchX - gridLeft, y = touch.snap.touchY - gridTop;
      if (x < 0 || x >= 9 * s || y < 0 || y >= 9 * s) return;
      g.selected = y / s * 9 + x / s;
    } else if (action == Notes) {
      g.pencil = !g.pencil;
      changed = true;
    } else if (action == Undo) {
      changed = g.undo();
      if (!changed) notice = tr(STR_SUDOKU_UNDO_EMPTY);
    } else if (action == Pad || action == Erase) {
      int d = action == Erase ? 0 : 1 + (touch.snap.touchX - gridLeft) / s;
      changed = g.edit(d);
      if (!changed) {
        if (g.given[g.selected])
          notice = tr(STR_SUDOKU_FIXED);
        else if (d && g.pencil && g.value[g.selected])
          notice = tr(STR_SUDOKU_ERASE_FIRST);
        else if (d && g.conflicts(g.selected, d))
          notice = tr(STR_SUDOKU_USED);
      }
    } else
      return;
    if (changed) failed = !save();
  }
  requestUpdate();
}
void SudokuActivity::render(RenderLock&&) {
  renderer.clearScreen();
  renderUi();
  bool cleanup =
      SETTINGS.refreshFrequency != CrossPointSettings::REFRESH_NEVER && ++paints >= SETTINGS.getRefreshFrequency();
  if (cleanup) paints = 0;
  renderer.displayBuffer(cleanup ? HalDisplay::HALF_REFRESH : HalDisplay::FAST_REFRESH);
}
void SudokuActivity::draw(UiScreen& screen) {
  auto& r = renderer;
  const auto& g = current.game;
  auto hit = [&](int x, int y, int w, int h, int action) {
    screen.frame().hit({int16_t(x), int16_t(y), int16_t(w), int16_t(h)}, 1, int16_t(action), freeink::ui::InputTouch);
  };
  auto text = [&](int cx, int cy, const char* t, int font, int offset, bool bold = false, bool ink = true) {
    auto style = bold ? EpdFontFamily::BOLD : EpdFontFamily::REGULAR;
    r.drawText(font, cx - r.getTextWidth(font, t, style) / 2, cy + offset - r.getFontAscenderSize(font), t, ink, style);
  };
  text(67, 45, tr(STR_BACK), UI_10_FONT_ID, 7);
  text(276, 45, tr(STR_GAMES_SUDOKU), UI_12_FONT_ID, 9, true);

  hit(15, 15, 108, 56, Back);
  auto button = [&](int y, const char* label, int id) {
    r.drawRoundedRect(111, y, 330, 66, 2, 8, true);
    text(276, y + 33, label, UI_12_FONT_ID, 9, true);
    hit(111, y, 330, 66, id);
  };
  if (r.getScreenWidth() != 552 || r.getScreenHeight() != 768) {
    text(r.getScreenWidth() / 2, 180, tr(STR_CARD_PORTRAIT), UI_10_FONT_ID, 7);
    return;
  }
  if (choosing) {
    text(276, 168, tr(STR_SUDOKU_CHOOSE), UI_12_FONT_ID, 9, true);
    text(276, 213,
         damaged               ? tr(STR_SUDOKU_DAMAGED)
         : started && !g.won() ? tr(STR_SUDOKU_REPLACE)
                               : tr(STR_SUDOKU_START),
         UI_10_FONT_ID, 7);
    for (int i = 0; i < 3; i++) button(268 + i * 90, I18N.get(levels[i]), Easy + i);
    if (started) button(570, tr(STR_CANCEL), Cancel);
    return;
  }
  text(470, 45, I18N.get(levels[g.level]), UI_10_FONT_ID, 7);
  if (g.won()) {
    text(276, 295, tr(STR_SUDOKU_SOLVED), NOTOSANS_18_FONT_ID, 13, true);
    button(410, tr(STR_SUDOKU_NEW), NewGame);
    if (failed) text(276, 550, leaveWarning ? tr(STR_SUDOKU_LEAVE) : tr(STR_SUDOKU_FAILED), UI_10_FONT_ID, 7);
    return;
  }
  hit(gridLeft, gridTop, 486, 486, Board);
  hit(gridLeft, 583, 486, 67, Pad);
  for (int i = 0; i <= 9; i++) {
    const int t = i % 3 ? 1 : 3;
    r.fillRect(gridLeft + i * s - t / 2, gridTop - 1, t, 489);
    r.fillRect(gridLeft - 1, gridTop + i * s - t / 2, 489, t);
  }
  for (int y = 0; y < 9; y++)
    for (int x = 0; x < 9; x++) {
      int cx = gridLeft + x * s + 27, cy = gridTop + y * s + 27;

      int index = y * 9 + x;
      int val = g.value[index];
      bool selected = index == g.selected;
      if (selected) r.fillRect(cx - 26, cy - 26, 53, 53);
      if (val && !selected && val == g.value[g.selected]) r.drawRoundedRect(cx - 20, cy - 21, 41, 43, 2, 9, true);
      if (val) {
        char digit[] = {char('0' + val), 0};
        text(cx, cy, digit, NOTOSANS_18_FONT_ID, 13, g.given[index] != 0, !selected);
      }
      for (int n = 0; n < 9; n++)
        if (g.notes[index] & (1 << n)) {
          char ch[] = {char('1' + n), 0};
          text(cx + (n % 3 - 1) * 15, cy + (n / 3 - 1) * 15, ch, SMALL_FONT_ID, 5, false, !selected);
        }
    }
  for (int i = 0; i < 9; i++) {
    int cx = gridLeft + 27 + i * s;
    char ch[] = {char('1' + i), 0};
    r.drawRoundedRect(cx - 24, 589, 48, 56, 2, 7, true);
    text(cx, 617, ch, NOTOSANS_16_FONT_ID, 12, true);
  }
  if (failed || notice)
    text(276, 666, leaveWarning ? tr(STR_SUDOKU_LEAVE) : failed ? tr(STR_SUDOKU_FAILED) : notice, UI_10_FONT_ID, 7);
  else
    r.fillRect(32, 666, 489, 2);
  const char* labels[] = {tr(STR_CARD_UNDO), tr(STR_SUDOKU_ERASE), tr(STR_SUDOKU_NOTES), tr(STR_SUDOKU_NEW)};
  const int widths[] = {98, 100, 104, 136};
  int left = 42;
  for (int i = 0; i < 4; i++) {
    const int w = widths[i];
    r.drawRoundedRect(left, 687, w, 54, 2, 6, true);
    hit(left, 682, w, 64, Undo + i);
    bool active = i == 2 && g.pencil;
    if (active) r.fillRect(left + 3, 690, w - 6, 48);
    text(left + w / 2, 714, labels[i], UI_10_FONT_ID, 7, active, !active);
    left += w + 10;
  }
}
