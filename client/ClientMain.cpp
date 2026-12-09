#include <SFML/Graphics.hpp>
#include <chrono>
#include <iostream>
#include <memory>
#include <string>

#include "../net/ClientSession.h"
#include "../net/MoneyRng.h"
#include "../net/RulesGame.h"
#include "../net/Server.h"
#include "../net/SfmlTransport.h"
#include "GameScreen.h"
#include "MenuScreen.h"

const unsigned short GAME_PORT = 7777;
const std::string LOCAL_HOST = "127.0.0.1";

static long long nowMs() {
  using namespace std::chrono;
  return duration_cast<milliseconds>(steady_clock::now().time_since_epoch())
      .count();
}

int main() {
  sf::Font font;
  if (!font.openFromFile("impact.ttf")) {
    std::cout << "Could not load impact.ttf" << std::endl;
    return 1;
  }

  sf::RenderWindow window(sf::VideoMode({1200, 900}), "Stockopoly");
  window.setFramerateLimit(60);
  MenuScreen menu(window, font);

  // creating a room means this program hosts: the server runs right here and
  // is stepped once per frame next to the host's own client
  std::unique_ptr<Server> pServer;
  std::unique_ptr<ClientSession> pSession;
  std::unique_ptr<GameScreen> pGame;

  while (window.isOpen()) {
    while (const std::optional event = window.pollEvent()) {
      if (event->is<sf::Event::Closed>()) {
        window.close();
      } else if (pGame == nullptr) {
        menu.handleEvent(*event);
      }
    }

    window.clear(sf::Color(204, 255, 204));
    if (pServer != nullptr) {
      pServer->step(nowMs());
    }

    if (pGame != nullptr) {
      pGame->update();
      pGame->draw();
    } else {
      MenuScreen::Choice choice = menu.draw();
      std::string host = menu.getHost();
      std::string code = menu.getCode();

      if (choice == MenuScreen::CREATE) {
        std::unique_ptr<SfmlServerTransport> pListener =
            std::make_unique<SfmlServerTransport>(GAME_PORT);
        if (pListener->isListening()) {
          pServer = std::make_unique<Server>(
              std::move(pListener), std::make_unique<RulesGameFactory>(),
              std::make_unique<MoneyRng>());
          host = LOCAL_HOST;
          code = pServer->getRoomCode();
        } else {
          menu.setStatus("Could not host: port " + std::to_string(GAME_PORT) +
                         " is busy");
          choice = MenuScreen::NONE;
        }
      }
      if (choice != MenuScreen::NONE) {
        std::unique_ptr<SfmlClientTransport> pTransport =
            std::make_unique<SfmlClientTransport>(host, GAME_PORT);
        if (pTransport->isConnected()) {
          pSession = std::make_unique<ClientSession>(std::move(pTransport),
                                                     menu.getName());
          pGame = std::make_unique<GameScreen>(window, font, *pSession, code,
                                               menu.getName());
        } else {
          menu.setStatus("Connection: could not reach " + host);
        }
      }
    }
    window.display();
  }
  return 0;
}
