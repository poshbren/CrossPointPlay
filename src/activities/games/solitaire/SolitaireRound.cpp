#include "SolitaireRound.h"

#include <HalStorage.h>

#include <algorithm>

namespace solitaire {
namespace {
constexpr const char* files[] = {"/.crosspoint/solitaire-v1-a.bin", "/.crosspoint/solitaire-v1-b.bin"};
// Version 1: magic, generation, best, undo depth, nine snapshots, checksum. Little endian.
using detail::End;
using detail::Header;
using detail::Record;

uint32_t read32(const uint8_t* p) {
  return p[0] | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
}
void write32(uint8_t* p, uint32_t value) {
  for (int i = 0; i < 4; ++i) p[i] = value >> (8 * i);
}
uint32_t checksum(const Record& data) {
  uint32_t hash = 2166136261u;
  for (int i = 0; i < End; ++i) hash = (hash ^ data[i]) * 16777619u;
  return hash;
}
bool readSlot(int slot, Record& data) {
  HalFile file;
  if (!Storage.openFileForRead("SOL", files[slot], file)) return false;
  const bool ok = file.size() == data.size() && file.read(data.data(), data.size()) == static_cast<int>(data.size());
  if (!file.close() || !ok || read32(data.data()) != 0x014c4f53 || data[10] > 8 || data[8] + 256 * data[9] > 625 ||
      checksum(data) != read32(data.data() + End))
    return false;
  SolitaireGame::Snapshot state{};
  for (int i = 0; i <= data[10]; ++i) {
    std::copy_n(data.data() + Header + i * state.size(), state.size(), state.begin());
    if (!SolitaireGame::valid(state)) return false;
  }
  return true;
}
}  // namespace

bool SolitaireRound::load() {
  bool found = false;
  for (int slot = 0; slot < 2; ++slot) {
    if (!Storage.exists(files[slot])) continue;
    found = true;
    if (!readSlot(slot, data)) continue;
    const uint32_t serial = read32(data.data() + 4);
    if (active >= 0 && serial - generation >= 0x80000000u) continue;
    generation = serial;
    active = slot;
    depth = data[10];
    best = data[8] + 256 * data[9];
    for (int i = 0; i <= depth; ++i) {
      auto& state = positions[i];
      std::copy_n(data.data() + Header + i * state.size(), state.size(), state.begin());
    }
  }
  if (active >= 0) return game.restore(positions[depth]);
  replacing = found;
  return !found;
}

bool SolitaireRound::save() {
  data.fill(0);
  write32(data.data(), 0x014c4f53);
  write32(data.data() + 4, generation + 1);
  data[8] = best & 255;
  data[9] = best >> 8;
  data[10] = depth;
  for (int i = 0; i <= depth; ++i) {
    const auto& state = positions[i];
    std::copy(state.begin(), state.end(), data.data() + Header + i * state.size());
  }
  write32(data.data() + End, checksum(data));
  const int slot = active == 0 ? 1 : 0;
  HalFile file;
  if (!Storage.exists("/.crosspoint") && !Storage.mkdir("/.crosspoint")) return false;
  if (!Storage.openFileForWrite("SOL", files[slot], file)) return false;
  const bool ok = file.write(data.data(), data.size()) == data.size();
  if (!file.close() || !ok) return false;
  // After a confirmed reset, a previously unreadable slot could have a higher generation.
  if (replacing && Storage.exists(files[1]) && !Storage.remove(files[1])) return false;
  replacing = false;
  active = slot;
  ++generation;
  return true;
}
}  // namespace solitaire
