#pragma once
#include "GameView.h"

#include <memory>
#include <string>
#include <vector>

struct PlayerSetup {
  std::string name;
  int colorIndex = 0;
  bool isBot = false;
};

struct GameConfig {
  std::vector<PlayerSetup> players;
  unsigned seed = 0;
  int roundLimit = 0;
  int marketOpenTicks = 10;
};

struct ActionArgs {
  std::string symbol;
  int quantity = 0;
  int spaceIndex = -1;
  int otherSpaceIndex = -1;
  int targetSeat = -1;
  int amount = 0;
};

struct ActionResult {
  bool ok = true;
  std::string reason;
};

// everything the server needs from the rules. RulesGame wraps Aaron's Group
// behind this and StubGame fakes it for tests
class Game {
public:
  virtual ~Game() = default;
  virtual ActionResult apply(int seat, const std::string &action,
                             const ActionArgs &args) = 0;
  virtual bool isBurstPending() const = 0;
  virtual void tickBurst() = 0;
  virtual bool isFinished() const = 0;
  virtual int getCurrentPlayer() const = 0;
  virtual GameView getView() const = 0;
  virtual std::vector<GameEvent> takeEvents() = 0;
};

class GameFactory {
public:
  virtual ~GameFactory() = default;
  virtual std::unique_ptr<Game> create(const GameConfig &config) = 0;
};
