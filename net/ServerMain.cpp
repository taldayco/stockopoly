#include <chrono>
#include <iostream>
#include <memory>
#include <string>
#include <thread>

#include "MoneyRng.h"
#include "RulesGame.h"
#include "Server.h"
#include "SfmlTransport.h"

const unsigned short DEFAULT_PORT = 7777;
const int LOOP_SLEEP_MS = 15;

static long long nowMs() {
  using namespace std::chrono;
  return duration_cast<milliseconds>(steady_clock::now().time_since_epoch())
      .count();
}

int main(int argc, char **argv) {
  unsigned short port = DEFAULT_PORT;
  if (argc > 1) {
    port = static_cast<unsigned short>(std::stoi(argv[1]));
  }

  std::unique_ptr<SfmlServerTransport> pTransport =
      std::make_unique<SfmlServerTransport>(port);
  if (!pTransport->isListening()) {
    std::cout << "Could not listen on port " << port << std::endl;
    return 1;
  }

  Server server(std::move(pTransport), std::make_unique<RulesGameFactory>(),
                std::make_unique<MoneyRng>());
  std::cout << "Stockopoly server listening on port " << port << std::endl;
  std::cout << "Room code: " << server.getRoomCode() << std::endl;

  while (true) {
    server.step(nowMs());
    std::this_thread::sleep_for(std::chrono::milliseconds(LOOP_SLEEP_MS));
  }
  return 0;
}
