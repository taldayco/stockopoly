#pragma once
#include "Game.h"
#include "StubRng.h"

// fake rules with just enough behavior to drive the server in tests
class StubGame : public Game {
public:
  explicit StubGame(const GameConfig &newConfig);

  ActionResult apply(int seat, const std::string &action,
                     const ActionArgs &args) override;
  bool isBurstPending() const override;
  void tickBurst() override;
  bool isFinished() const override;
  int getCurrentPlayer() const override;
  GameView getView() const override;
  std::vector<GameEvent> takeEvents() override;

  void setNextRoll(int newD1, int newD2);

private:
  void rollDice(int seat);
  void endTurn();
  ActionResult trade(int seat, const std::string &action,
                     const ActionArgs &args);
  void emit(const GameEvent &event);

  GameConfig config;
  StubRng rng;
  int currentSeat;
  int round;
  int burstTicks;
  bool finished;
  int nextD1;
  int nextD2;
  std::vector<int> cash;
  std::vector<int> position;
  std::vector<GameEvent> events;
};

class StubGameFactory : public GameFactory {
public:
  StubGameFactory();
  std::unique_ptr<Game> create(const GameConfig &config) override;
  StubGame *getLastGame() const;

private:
  StubGame *pLastGame;
};
