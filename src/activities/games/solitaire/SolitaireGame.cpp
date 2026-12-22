#include "SolitaireGame.h"

#include <algorithm>
#include <numeric>
#include <random>

namespace solitaire {
namespace {
bool validColumn(int col) { return col >= 0 && col < 7; }
bool isRed(Suit suit) { return suit == Hearts || suit == Diamonds; }

bool follows(Card upper, Card lower) { return upper.rank == lower.rank + 1 && isRed(upper.suit) != isRed(lower.suit); }
}  // namespace

void SolitaireGame::newGame(uint32_t seed) {
  // Shuffle IDs so the stack holds 52 bytes instead of 52 full cards.
  std::array<uint8_t, 52> order{};
  std::iota(order.begin(), order.end(), 0);
  std::minstd_rand random(seed);
  for (int last = 51; last > 0; --last) {
    std::uniform_int_distribution<int> pick(0, last);
    std::swap(order[last], order[pick(random)]);
  }
  distribute([&order](int i) { return Card{order[i] % 13 + 1, static_cast<Suit>(order[i] / 13)}; });
}

bool SolitaireGame::deal(const Deck& deck) {
  bool seen[4][13]{};
  for (Card card : deck) {
    if (card.rank < 1 || card.rank > 13 || card.suit < Spades || card.suit > Diamonds) return false;
    if (seen[card.suit][card.rank - 1]) return false;
    seen[card.suit][card.rank - 1] = true;
  }

  distribute([&deck](int i) { return deck[i]; });
  return true;
}

template <typename CardAt>
void SolitaireGame::distribute(CardAt cardAtIndex) {
  int next = 0;
  for (int row = 0; row < 7; ++row) {
    for (int col = row; col < 7; ++col) {
      columns[col].cards[row] = cardAtIndex(next++);
    }
    columns[row].size = row + 1;
    columns[row].hidden = row;
  }
  for (Card& card : stock) card = cardAtIndex(next++);
  remaining = static_cast<int>(stock.size());
  drawn = 0;
  foundations.fill(0);
  actions = 0;
}

int SolitaireGame::columnSize(int col) const { return validColumn(col) ? columns[col].size : 0; }
int SolitaireGame::hiddenCount(int col) const { return validColumn(col) ? columns[col].hidden : 0; }

const Card* SolitaireGame::cardAt(int col, int row) const {
  if (row < 0 || row >= columnSize(col)) return nullptr;
  return &columns[col].cards[row];
}

int SolitaireGame::foundationRank(Suit suit) const {
  return suit >= Spades && suit <= Diamonds ? foundations[suit] : 0;
}

bool SolitaireGame::won() const {
  return std::all_of(foundations.begin(), foundations.end(), [](int rank) { return rank == 13; });
}

bool SolitaireGame::canAutoComplete() const {
  return !won() && std::all_of(columns.begin(), columns.end(), [](const Column& col) { return col.hidden == 0; });
}

bool SolitaireGame::autoComplete() {
  if (!canAutoComplete()) return false;
  const auto before = snapshot();
  // Each remaining suit's next card is either accessible by cycling the stock
  // or covered only by lower ranks. A full pass must therefore make progress.
  int draws = 0;
  while (!won()) {
    bool moved = wasteToFoundation();
    for (int col = 0; col < 7; ++col) {
      if (columnToFoundation(col)) moved = true;
    }
    if (moved) {
      draws = 0;
    } else if (draws >= remaining + 1 || !draw()) {
      restore(before);
      return false;
    } else {
      ++draws;
    }
  }
  return true;
}

bool SolitaireGame::draw() {
  if (remaining == 0) return false;
  drawn = drawn == remaining ? 0 : drawn + 1;
  countAction();
  return true;
}

void SolitaireGame::removeWaste() {
  --drawn;
  --remaining;
  for (int i = drawn; i < remaining; ++i) stock[i] = stock[i + 1];
}

void SolitaireGame::Column::truncate(int length) {
  size = length;
  if (size && hidden == size) --hidden;
}

bool SolitaireGame::accepts(int destination, Card card, int count) const {
  if (!validColumn(destination)) return false;
  const Column& target = columns[destination];
  if (target.size + count > static_cast<int>(target.cards.size())) return false;
  return target.size ? follows(target.cards[target.size - 1], card) : card.rank == 13;
}

bool SolitaireGame::moveRun(int source, int firstRow, int destination) {
  if (!validColumn(source) || source == destination) return false;
  Column& from = columns[source];
  if (firstRow < from.hidden || firstRow >= from.size) return false;
  for (int i = firstRow + 1; i < from.size; ++i) {
    if (!follows(from.cards[i - 1], from.cards[i])) return false;
  }
  if (!accepts(destination, from.cards[firstRow], from.size - firstRow)) return false;
  Column& to = columns[destination];
  for (int i = firstRow; i < from.size; ++i) to.cards[to.size++] = from.cards[i];
  from.truncate(firstRow);
  countAction();
  return true;
}

bool SolitaireGame::wasteToColumn(int destination) {
  if (!drawn || !accepts(destination, *wasteTop(), 1)) return false;
  Column& to = columns[destination];
  to.cards[to.size++] = *wasteTop();
  removeWaste();
  countAction();
  return true;
}

bool SolitaireGame::promote(Card card) {
  if (card.rank != foundations[card.suit] + 1) return false;
  foundations[card.suit] = card.rank;
  return true;
}

bool SolitaireGame::wasteToFoundation() {
  if (!drawn || !promote(*wasteTop())) return false;
  removeWaste();
  countAction();
  return true;
}

bool SolitaireGame::columnToFoundation(int source) {
  if (columnSize(source) == 0) return false;
  Column& from = columns[source];
  if (!promote(from.cards[from.size - 1])) return false;
  from.truncate(from.size - 1);
  countAction();
  return true;
}

bool SolitaireGame::foundationToColumn(Suit suit, int destination) {
  const Card card{foundationRank(suit), suit};
  if (won() || !card.rank || !accepts(destination, card, 1)) return false;
  Column& to = columns[destination];
  to.cards[to.size++] = card;
  --foundations[suit];
  countAction();
  return true;
}

// Even a complete board is worth at most 625 points before the action cost.
void SolitaireGame::countAction() { actions = std::min(625, actions + 1); }

int SolitaireGame::score() const {
  int points = 21 * 5 - actions;
  for (const auto& col : columns) points -= col.hidden * 5;
  for (int rank : foundations) points += rank * 10;
  return std::max(0, points);
}

namespace {
constexpr int Foundations = 14, Remaining = 18, Drawn = 19, Actions = 20, Cards = 22;
int id(Card card) { return card.suit * 13 + card.rank - 1; }
Card decode(int value) { return {value % 13 + 1, static_cast<Suit>(value / 13)}; }
int actionCount(const SolitaireGame::Snapshot& state) { return state[Actions] + 256 * state[Actions + 1]; }
}  // namespace

SolitaireGame::Snapshot SolitaireGame::snapshot() const {
  Snapshot state{};
  int next = Cards;
  for (int i = 0; i < 7; ++i) {
    const auto& col = columns[i];
    state[2 * i] = col.size;
    state[2 * i + 1] = col.hidden;
    for (int row = 0; row < col.size; ++row) state[next++] = id(col.cards[row]);
  }
  for (int i = 0; i < 4; ++i) state[Foundations + i] = foundations[i];
  state[Remaining] = remaining;
  state[Drawn] = drawn;
  state[Actions] = actions & 255;
  state[Actions + 1] = actions >> 8;
  for (int i = 0; i < remaining; ++i) state[next++] = id(stock[i]);
  return state;
}

bool SolitaireGame::valid(const Snapshot& state) {
  if (state[Remaining] > 24 || state[Drawn] > state[Remaining] || actionCount(state) > 625) return false;
  // Check IDs before converting any visible pair to a Suit.
  if (std::any_of(state.begin() + Cards, state.end(), [](uint8_t value) { return value >= 52; })) return false;
  int total = state[Remaining];
  bool seen[52]{};
  for (int i = 0; i < 4; ++i) {
    const int rank = state[Foundations + i];
    if (rank > 13) return false;
    total += rank;
    for (int j = 0; j < rank; ++j) seen[13 * i + j] = true;
  }
  int next = Cards;
  for (int i = 0; i < 7; ++i) {
    const int size = state[2 * i], hidden = state[2 * i + 1];
    total += size;
    if (total > 52 || hidden > i || hidden > std::max(0, size - 1) || size - hidden > 13) return false;
    for (int j = hidden + 1; j < size; ++j)
      if (!follows(decode(state[next + j - 1]), decode(state[next + j]))) return false;
    next += size;
  }
  if (total != 52) return false;
  for (int i = Cards; i < next + state[Remaining]; ++i) {
    const int value = state[i];
    if (seen[value]) return false;
    seen[value] = true;
  }
  return true;
}

bool SolitaireGame::restore(const Snapshot& state) {
  if (!valid(state)) return false;
  int next = Cards;
  for (int i = 0; i < 7; ++i) {
    auto& col = columns[i];
    col.size = state[2 * i];
    col.hidden = state[2 * i + 1];
    for (int j = 0; j < col.size; ++j) col.cards[j] = decode(state[next++]);
  }
  for (int i = 0; i < 4; ++i) foundations[i] = state[Foundations + i];
  remaining = state[Remaining];
  drawn = state[Drawn];
  actions = actionCount(state);
  for (int i = 0; i < remaining; ++i) stock[i] = decode(state[next++]);
  return true;
}
}  // namespace solitaire
