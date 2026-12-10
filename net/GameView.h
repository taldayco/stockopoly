#pragma once
#include <string>
#include <utility>
#include <vector>

struct HoldingView {
  std::string symbol;
  int shares = 0;
  int costBasis = 0;
};

struct PlayerView {
  int seat = 0;
  std::string name;
  int colorIndex = 0;
  int cash = 0;
  int position = 0;
  bool inJail = false;
  int jailTurns = 0;
  int jailCards = 0;
  bool bankrupt = false;
  bool isBot = false;
  int netWorth = 0;
  std::vector<HoldingView> holdings;
};

struct SquareView {
  std::string name;
  int ownerSeat = -1;
  int price = 0;
  int buildCost = 0;
  int houses = 0;
  bool mortgaged = false;
};

struct StockView {
  std::string symbol;
  int price = 0;
  int lastPercent = 0;
  std::vector<int> history;
};

// the fields mean different things per kind. in an auction seat is the player
// bidding next and creditorSeat the high bidder. in a trade seat is the player
// who has to answer and creditorSeat the one who made the offer
struct PendingView {
  std::string kind = "None";
  int seat = -1;
  int spaceIndex = -1;
  int otherSpaceIndex = -1;
  std::string cardText;
  int amount = 0;
  int creditorSeat = -1;
  int ticksRemaining = 0;
};

// plain data only so it can be turned into json and drawn by the client
// without the client ever touching the rules
struct GameView {
  std::string phase;
  int round = 0;
  int currentSeat = 0;
  unsigned seed = 0;
  int roundLimit = 0;
  int d1 = 0;
  int d2 = 0;
  int winnerSeat = -1;
  PendingView pending;
  std::vector<PlayerView> players;
  std::vector<SquareView> squares;
  std::vector<StockView> stocks;
};

struct GameEvent {
  std::string type;
  int seat = -1;
  int otherSeat = -1;
  int from = -1;
  int to = -1;
  int d1 = 0;
  int d2 = 0;
  int amount = 0;
  std::string text;
  bool flag = false;
  std::vector<std::pair<std::string, int>> changes;
};
