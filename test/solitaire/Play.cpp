#include <iostream>
#include <sstream>
#include <string>

#include "SolitaireGame.h"

using namespace solitaire;

namespace {
const char* RANKS[] = {"-", "A", "2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K"};
constexpr char SUITS[] = "SHCD";

void show(const SolitaireGame& g) {
  std::cout << "\nStock " << g.stockCount() << "   Waste ";
  if (auto c = g.wasteTop())
    std::cout << RANKS[c->rank] << SUITS[c->suit];
  else
    std::cout << "-";
  std::cout << "   Foundations";
  for (Suit suit : {Spades, Hearts, Clubs, Diamonds}) {
    std::cout << "  " << SUITS[suit] << "=" << RANKS[g.foundationRank(suit)];
  }
  std::cout << '\n';
  for (int col = 0; col < 7; ++col) {
    std::cout << col + 1 << " |";
    for (int row = 0; row < g.columnSize(col); ++row) {
      const Card& card = *g.cardAt(col, row);
      if (row < g.hiddenCount(col))
        std::cout << " ##";
      else
        std::cout << ' ' << RANKS[card.rank] << SUITS[card.suit];
    }
    std::cout << '\n';
  }
}

bool move(SolitaireGame& game, std::istringstream& input, const std::string& command) {
  if (command == "draw") return game.draw();
  if (command == "up") return game.wasteToFoundation();
  int col;
  if (!(input >> col) || col < 1 || col > 7) return false;
  --col;
  if (command == "waste") return game.wasteToColumn(col);
  if (command == "send") return game.columnToFoundation(col);
  if (command == "move") {
    int target, count;
    if (!(input >> target >> count) || target < 1 || target > 7 || count < 1 || count > 13) return false;
    return game.moveRun(col, game.columnSize(col) - count, target - 1);
  }
  if (command == "back") {
    char suit;
    if (!(input >> suit)) return false;
    for (Suit s : {Spades, Hearts, Clubs, Diamonds}) {
      if (SUITS[s] == suit) return game.foundationToColumn(s, col);
    }
  }
  return false;
}
}  // namespace

int main() {
  uint32_t seed = 42;
  SolitaireGame game(seed);
  std::cout << "Klondike | ## hidden | S spades, H hearts, C clubs, D diamonds\n"
               "draw = draw or recycle   waste 3 = waste to column 3   up = waste to foundation\n"
               "move 3 5 2 = move two cards from 3 to 5   send 4 = column 4 to foundation\n"
               "back 3 H = hearts foundation to 3   new = next deal   quit = exit\n";
  for (;;) {
    show(game);
    if (game.won()) {
      std::cout << "You won!\n";
      break;
    }
    std::string line;
    std::cout << "> ";
    if (!std::getline(std::cin, line)) break;
    std::istringstream input(line);
    std::string command;
    input >> command;
    if (command == "quit") break;
    if (command == "new")
      game.newGame(++seed);
    else if (!move(game, input, command))
      std::cout << "Unknown command or illegal move.\n";
  }
}
