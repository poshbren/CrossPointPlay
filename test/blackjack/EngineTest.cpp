#include <cassert>
#include <cstdio>

#include "BlackjackGame.h"
using namespace blackjack;
int main() {
  Game g;
  assert(!g.act(Deal) && g.bank == 100);
  assert(g.act(Five) && g.act(Ten) && g.bet == 15 && g.act(ClearBet) && g.bet == 0);
  for (int i = 0; i < 10; i++) assert(g.act(Ten));
  assert(!g.act(Five) && !g.act(Ten));
  auto scripted = [](int a, int b, int c, int d, int e) {
    Game g;
    g.bet = 100;
    int i = 0;
    for (int rank : {a, b, c, d, e}) g.deck[i++] = {rank, solitaire::Spades};
    g.open();
    return g;
  };
  g = scripted(1, 10, 13, 1, 5);
  assert(g.bank == 100 && g.phase == Result);
  g = scripted(1, 9, 11, 10, 2);
  assert(g.bank == 200);
  g = scripted(10, 1, 8, 6, 7);
  g.act(Stand);
  assert(g.bank == 200 && g.dealer.count == 2);
  g = scripted(10, 1, 8, 12, 7);
  assert(g.bank == 0 && g.phase == Over && g.act(Restart) && g.bank == 100);
  g = scripted(1, 10, 1, 9, 10);
  g.act(Hit);
  assert(g.player.total() == 12);
  g = scripted(10, 10, 6, 7, 9);
  assert(g.act(Hit) && g.phase == Over && g.outcome == Outcome::PlayerBust);
  g = scripted(10, 10, 6, 6, 10);
  assert(g.act(Stand) && g.bank == 200 && g.outcome == Outcome::DealerBust);
  g = scripted(9, 10, 7, 7, 5);
  assert(g.act(Hit) && g.player.total() == 21 && g.bank == 200);
  Game carry;
  carry.bet = 60;
  carry.deck[0].rank = 10;
  carry.deck[1].rank = 10;
  carry.deck[2].rank = 6;
  carry.deck[3].rank = 8;
  carry.open();
  assert(carry.act(Stand));
  assert(carry.act(Next) && carry.bet == 40 && carry.round == 2 && !carry.act(Five));
  int end = 0;
  for (int seed = 1; seed <= 50000; seed++) {
    Game t;
    t.bet = 100;
    assert(t.act(Deal, seed));
    bool seen[52] = {};
    for (auto c : t.deck) {
      int i = 13 * c.suit + c.rank - 1;
      assert(!seen[i]);
      seen[i] = true;
    }
    while (t.phase == Playing) t.act(t.player.total() < seed % 22 ? Hit : Stand);
    assert(t.bank == 100 + t.delta && t.player.count <= 11 && t.dealer.count <= 11);
    if (t.bank == 0) {
      assert(t.phase == Over && t.act(Restart));
      assert(t.phase == Betting && t.bank == 100 && !t.bet && t.round == 1 && !t.delta && !t.pos);
      assert(!t.player.count && !t.dealer.count && t.act(Five) && t.act(Deal, seed + 1));
      end++;
    } else
      assert(t.act(Next) && t.phase == Betting);
  }
  printf("50,000 hands passed. %d restarts.\n", end);
}
