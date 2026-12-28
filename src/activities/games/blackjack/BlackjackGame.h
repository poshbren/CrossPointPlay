#pragma once
#include <algorithm>
#include <cstdint>
#include <random>

#include "../solitaire/Card.h"

namespace blackjack {
struct Hand {
  // The 12 lowest cards in one deck total 24, so a hand cannot draw a 13th.
  solitaire::Card cards[12]{};
  int count = 0;
  int total(bool hide = false) const {
    int sum = 0, aces = 0;
    for (int i = 0; i < (hide ? 1 : count); i++) {
      int rank = cards[i].rank;
      sum += std::min(rank, 10);
      if (rank == 1) ++aces;
    }
    return sum + (aces && sum <= 11 ? 10 : 0);
  }
};
enum Phase { Betting, Playing, Result, Over };
enum class Outcome { DealerBust, PlayerWin, Push, DealerWin, Natural, DealerNatural, PlayerBust };
enum Action { Back = 1, ClearBet, Five, Ten, Deal, Hit, Stand, Next, Restart };
struct Game {
  int bank = 100, bet = 0, round = 1, delta = 0;
  Phase phase = Betting;
  Hand dealer, player;
  solitaire::Card deck[52]{};
  int pos = 0;
  Outcome outcome = Outcome::Push;
  void draw(Hand& h) { h.cards[h.count++] = deck[pos++]; }
  void finish(Outcome why, int sign) {
    outcome = why;
    delta = sign * bet;
    bank += bet + delta;
    phase = bank ? Result : Over;
  }
  void settle() {
    while (dealer.total() < 17) draw(dealer);
    int d = dealer.total(), p = player.total();
    if (d > 21)
      finish(Outcome::DealerBust, 1);
    else if (p > d)
      finish(Outcome::PlayerWin, 1);
    else if (p == d)
      finish(Outcome::Push, 0);
    else
      finish(Outcome::DealerWin, -1);
  }
  void open() {
    bank -= bet;
    phase = Playing;
    for (int i = 0; i < 2; i++) {
      draw(player);
      draw(dealer);
    }
    if (player.total() == 21 && dealer.total() == 21)
      finish(Outcome::Push, 0);
    else if (player.total() == 21)
      finish(Outcome::Natural, 1);
    else if (dealer.total() == 21)
      finish(Outcome::DealerNatural, -1);
  }
  bool act(int a, uint32_t seed = 1) {
    if (phase == Betting) {
      if (a == ClearBet && bet)
        bet = 0;
      else if (a == Five && bank - bet >= 5)
        bet += 5;
      else if (a == Ten && bank - bet >= 10)
        bet += 10;
      else if (a == Deal && bet) {
        for (int i = 0; i < 52; i++) deck[i] = {i % 13 + 1, solitaire::Suit(i / 13)};
        std::shuffle(deck, deck + 52, std::minstd_rand(seed));
        open();
      } else
        return false;
    } else if (phase == Playing) {
      if (a == Stand)
        settle();
      else if (a == Hit) {
        draw(player);
        if (player.total() > 21)
          finish(Outcome::PlayerBust, -1);
        else if (player.total() == 21)
          settle();
      } else
        return false;
    } else if (phase == Result && a == Next) {
      player = {};
      dealer = {};
      pos = 0;
      phase = Betting;
      ++round;
      bet = std::min(bet, bank);
    } else if (phase == Over && a == Restart) {
      bank = 100;
      round = 1;
      bet = delta = pos = 0;
      dealer.count = player.count = 0;
      phase = Betting;
      outcome = Outcome::Push;
    } else
      return false;
    return true;
  }
};
}  // namespace blackjack
