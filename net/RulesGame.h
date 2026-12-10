#pragma once
#include "Game.h"

#include <map>
#include <memory>
#include <string>
#include <vector>

class Spaces;
class Deck;
class Group;

// lets the server drive Aaron's Group through the Game interface without
// Group knowing anything about the network
class RulesGame : public Game {
public:
  explicit RulesGame(const GameConfig &newConfig);
  ~RulesGame() override;

  ActionResult apply(int seat, const std::string &action,
                     const ActionArgs &args) override;
  bool isBurstPending() const override;
  void tickBurst() override;
  bool isFinished() const override;
  int getCurrentPlayer() const override;
  GameView getView() const override;
  std::vector<GameEvent> takeEvents() override;

private:
  ActionResult changeProperty(int seat, const std::string &action, int spot);
  ActionResult roll(int seat);
  void recordPrices();
  void emit(const GameEvent &event);

  GameConfig config;
  std::unique_ptr<Spaces> pSpaces;
  std::unique_ptr<Deck> pDeck;
  std::unique_ptr<Group> pGroup;
  int burstTicks;
  int winnerSeat;
  std::map<std::string, std::vector<int>> priceHistory;
  std::vector<GameEvent> events;
};

class RulesGameFactory : public GameFactory {
public:
  std::unique_ptr<Game> create(const GameConfig &config) override;
};
