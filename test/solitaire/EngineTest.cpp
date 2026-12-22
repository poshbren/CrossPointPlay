#include <algorithm>
#include <cassert>
#include <iostream>
#include <random>

#include "SolitaireRound.h"

using namespace solitaire;
using Deck = SolitaireGame::Deck;

namespace {
Deck ordered() {
  Deck deck{};
  int index = 0;
  for (Suit suit : {Spades, Hearts, Clubs, Diamonds}) {
    for (int rank = 1; rank <= 13; ++rank) deck[index++] = {rank, suit};
  }
  return deck;
}

void place(Deck& deck, int index, Card card) {
  const auto match =
      std::find_if(deck.begin(), deck.end(), [card](Card c) { return c.suit == card.suit && c.rank == card.rank; });
  assert(match != deck.end());
  std::swap(deck[index], *match);
}

// Inspect a copy so drawing every remaining card cannot change the game under test.
void checkDeck(SolitaireGame game) {
  bool seen[4][13]{};
  int total = 0;
  auto visit = [&](Card c) {
    assert(c.rank >= 1 && c.rank <= 13 && c.suit >= Spades && c.suit <= Diamonds);
    assert(!seen[c.suit][c.rank - 1]);
    seen[c.suit][c.rank - 1] = true;
    ++total;
  };
  for (int col = 0; col < 7; ++col) {
    const int hidden = game.hiddenCount(col);
    const int count = game.columnSize(col);
    assert(hidden >= 0 && hidden <= 6 && (count ? hidden < count : hidden == 0));
    for (int i = 0; i < count; ++i) {
      Card card = *game.cardAt(col, i);
      visit(card);
      if (i > hidden) {
        Card previous = *game.cardAt(col, i - 1);
        assert(previous.rank == card.rank + 1);
        assert((previous.suit % 2) != (card.suit % 2));
      }
    }
  }
  for (Suit suit : {Spades, Hearts, Clubs, Diamonds}) {
    for (int r = 1; r <= game.foundationRank(suit); ++r) visit({r, suit});
  }
  const int remaining = game.stockCount() + game.wasteCount();
  if (remaining) {
    while (game.stockCount()) assert(game.draw());
    assert(game.draw() && !game.wasteTop());
    for (int i = 0; i < remaining; ++i) {
      assert(game.draw());
      visit(*game.wasteTop());
    }
  }
  assert(total == 52);
}

void testDeal() {
  SolitaireGame game(42);
  assert(game.stockCount() == 24 && !game.wasteTop() && !game.won());
  assert(!game.wasteToFoundation() && !game.wasteToColumn(0));
  for (int col = 0; col < 7; ++col) {
    assert(game.columnSize(col) == col + 1 && game.hiddenCount(col) == col);
  }
  assert(!game.cardAt(-1, 0) && !game.cardAt(7, 0) && !game.cardAt(0, 1));
  checkDeck(game);
  Deck deck = ordered();
  assert(game.deal(deck));
  assert(game.cardAt(1, 1)->rank == 8);
  assert(game.draw() && game.wasteTop()->rank == 3);
  deck[0] = deck[1];
  assert(!game.deal(deck));
  deck[0].rank = 14;
  assert(!game.deal(deck));
  assert(game.stockCount() == 23 && game.wasteTop()->rank == 3);
  checkDeck(game);
}

void testRuns() {
  Deck deck = ordered();
  place(deck, 0, {13, Spades});
  place(deck, 7, {12, Hearts});
  place(deck, 13, {11, Clubs});
  place(deck, 18, {12, Clubs});
  place(deck, 22, {13, Hearts});
  place(deck, 28, {10, Diamonds});
  SolitaireGame g(1);
  assert(g.deal(deck));
  assert(!g.moveRun(1, 0, 0) && !g.moveRun(0, 0, 0));
  assert(!g.moveRun(-1, 0, 0) && !g.moveRun(0, 0, 7));
  assert(!g.moveRun(3, 3, 0) && !g.moveRun(2, 2, 0));
  assert(g.moveRun(2, 2, 1));
  assert(g.score() == 4);
  auto malformed = g.snapshot();
  malformed[25] = 255;  // Second face-up card in column two.
  assert(!g.restore(malformed));
  assert(g.hiddenCount(2) == 1 && g.columnSize(2) == 2);
  assert(!g.moveRun(1, 1, 4));
  assert(g.moveRun(1, 1, 0));
  assert(g.score() == 8);
  assert(g.hiddenCount(1) == 0 && g.cardAt(0, 2)->rank == 11);
  assert(g.draw() && g.wasteToColumn(0));
  assert(g.columnSize(0) == 4 && !g.wasteTop() && g.stockCount() == 23);
  checkDeck(g);
}

void testStock() {
  Deck deck = ordered();
  place(deck, 0, {1, Clubs});
  place(deck, 7, {2, Hearts});
  place(deck, 28, {9, Diamonds});
  place(deck, 29, {2, Clubs});
  place(deck, 30, {13, Hearts});
  SolitaireGame g(1);
  assert(g.deal(deck));
  assert(g.draw() && !g.wasteToFoundation());
  assert(g.draw() && !g.wasteToFoundation());
  assert(g.columnToFoundation(0));
  assert(!g.wasteToColumn(0) && !g.moveRun(1, 1, 0));
  assert(!g.foundationToColumn(Clubs, 0));
  assert(g.foundationToColumn(Clubs, 1));
  assert(g.columnToFoundation(1) && g.wasteToFoundation());
  assert(g.foundationRank(Clubs) == 2 && g.wasteTop()->rank == 9);
  assert(g.draw() && g.wasteToColumn(0));
  assert(g.cardAt(0, 0)->rank == 13);
  while (g.stockCount()) assert(g.draw());
  assert(g.wasteCount() == 22 && g.draw() && !g.wasteTop());
  assert(g.draw() && g.wasteTop()->rank == 9);
  assert(g.draw() && g.wasteTop()->rank == deck[31].rank && g.wasteTop()->suit == deck[31].suit);
  checkDeck(g);
}

void testWin() {
  // Place the first 28 cards in the order revealed when clearing each column in turn.
  const Deck sequence = ordered();
  Deck deck = sequence;
  int next = 0;
  for (int col = 0; col < 7; ++col) {
    for (int row = col; row >= 0; --row) deck[row * (13 - row) / 2 + col] = sequence[next++];
  }
  SolitaireRound round(1);
  auto& game = round.game;
  assert(game.deal(deck));
  const auto original = game.snapshot();
  assert(!game.autoComplete() && game.snapshot() == original);
  for (int col = 0; col < 7; ++col) {
    for (int i = 0; i <= col; ++i) {
      assert(game.columnToFoundation(col));
      if (col == 6 && i == 5) {
        auto finish = game;
        assert(finish.canAutoComplete() && finish.autoComplete());
        assert(finish.won() && finish.score() == 549 && !finish.autoComplete());
        assert(!game.won() && game.stockCount() == 24);
      }
    }
    assert(!game.columnToFoundation(col));
  }
  auto recycled = game;
  for (int i = 0; i < 24; ++i) assert(recycled.draw());
  assert(recycled.autoComplete() && recycled.score() == 524);
  for (int i = 0; i < 24; ++i) {
    assert(!game.won() && game.draw() && game.wasteToFoundation());
  }
  assert(game.won() && !game.draw() && !game.foundationToColumn(Hearts, 0));
  checkDeck(game);
  assert(round.record() && !round.canUndo());
  assert(game.score() == 549 && round.highScore() == 549);
  round.start(123);
  assert(!round.canUndo() && game.score() == 0 && round.highScore() == 549);
  assert(!game.won() && game.stockCount() == 24);
  checkDeck(game);
}

void testUndo() {
  SolitaireRound round(42);
  auto& g = round.game;
  assert(!round.undo() && !round.record());
  for (int i = 0; i < 17; ++i) assert(g.draw() && round.record());
  const auto position = g.snapshot();
  for (int i = 0; i < 8; ++i) assert(g.draw() && round.record());
  assert(g.stockCount() == 24);
  for (int i = 0; i < 8; ++i) assert(round.undo());
  assert(!round.undo() && g.snapshot() == position);
  auto broken = position;
  broken[0] = 255;
  assert(!g.restore(broken));
  broken = position;
  broken[22] = broken[23];
  assert(!g.restore(broken) && g.snapshot() == position);
  round.start(19);
  auto deck = ordered();
  place(deck, 7, {1, Clubs});
  assert(g.deal(deck) && round.record());
  const auto before = g.snapshot();
  assert(g.columnToFoundation(1) && round.record() && g.score() == 14);
  assert(round.undo() && g.score() == 0 && g.snapshot() == before);
}

void stress() {
  std::minstd_rand random(77);
  for (int seed = 1; seed <= 100; ++seed) {
    SolitaireGame g(seed);
    checkDeck(g);
    for (int step = 0; step < 500; ++step) {
      int col = random() % 7;
      switch (random() % 6) {
        case 0:
          g.draw();
          break;
        case 1:
          g.wasteToColumn(col);
          break;
        case 2:
          g.wasteToFoundation();
          break;
        case 3:
          g.columnToFoundation(col);
          break;
        case 4:
          g.moveRun(col, g.hiddenCount(col), random() % 7);
          break;
        case 5:
          g.foundationToColumn(static_cast<Suit>(random() % 4), col);
          break;
      }
      const auto saved = g.snapshot();
      assert(g.restore(saved) && g.snapshot() == saved);
      checkDeck(g);
    }
  }
}
}  // namespace

int main() {
  testDeal();
  std::cout << "PASS  Deal, hidden cards and invalid decks\n";
  testRuns();
  std::cout << "PASS  Runs, alternating colors and automatic flips\n";
  testStock();
  std::cout << "PASS  Stock, waste, recycling, foundations and empty columns\n";
  testWin();
  std::cout << "PASS  Complete deal to win, then restart\n";
  testUndo();
  std::cout << "PASS  Undo, score, high score and malformed positions\n";
  stress();
  std::cout << "PASS  50,000 attempted actions with full deck checks\n";
  std::cout << "Game state on this host: " << sizeof(SolitaireGame) << " bytes\n";
}
