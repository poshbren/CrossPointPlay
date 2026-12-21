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

bool SolitaireGame::draw() {
  if (remaining == 0) return false;
  drawn = drawn == remaining ? 0 : drawn + 1;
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
  return true;
}

bool SolitaireGame::wasteToColumn(int destination) {
  if (!drawn || !accepts(destination, *wasteTop(), 1)) return false;
  Column& to = columns[destination];
  to.cards[to.size++] = *wasteTop();
  removeWaste();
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
  return true;
}

bool SolitaireGame::columnToFoundation(int source) {
  if (columnSize(source) == 0) return false;
  Column& from = columns[source];
  if (!promote(from.cards[from.size - 1])) return false;
  from.truncate(from.size - 1);
  return true;
}

bool SolitaireGame::foundationToColumn(Suit suit, int destination) {
  const Card card{foundationRank(suit), suit};
  if (won() || !card.rank || !accepts(destination, card, 1)) return false;
  Column& to = columns[destination];
  to.cards[to.size++] = card;
  --foundations[suit];
  return true;
}
}  // namespace solitaire
