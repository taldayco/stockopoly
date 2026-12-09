#include "MenuScreen.h"

const float CENTER_X = 600.f;
const float FIELD_WIDTH = 420.f;
const float FIELD_HEIGHT = 48.f;
const int MAX_FIELD_LENGTH = 24;
const char BACKSPACE = 8;
const char TAB = 9;
const sf::Color PANEL_COLOR(153, 51, 0);
const sf::Color TEXT_COLOR(0, 0, 0);

MenuScreen::MenuScreen(sf::RenderWindow &newWindow, const sf::Font &newFont)
    : window(newWindow), font(newFont),
      createButton(newFont, "Create Room", 44, {440.f, 560.f}),
      joinButton(newFont, "Join Room", 44, {770.f, 560.f}),
      connectButton(newFont, "Connect", 44, {480.f, 620.f}),
      backButton(newFont, "Back", 44, {740.f, 620.f}),
      debugButton(newFont, "Debug", 36, {600.f, 640.f}), joining(false),
      active(NAME), mouseWasDown(false), status("Connection: closed") {}

void MenuScreen::handleEvent(const sf::Event &event) {
  const sf::Event::TextEntered *pText = event.getIf<sf::Event::TextEntered>();
  if (pText == nullptr) {
    return;
  }
  std::string &text = textOf(active);
  if (pText->unicode == BACKSPACE) {
    if (!text.empty()) {
      text.pop_back();
    }
  } else if (pText->unicode == TAB) {
    if (joining) {
      active = active == HOST ? CODE : (active == CODE ? NAME : HOST);
    }
  } else if (pText->unicode >= 32 && pText->unicode < 127 &&
             static_cast<int>(text.size()) < MAX_FIELD_LENGTH) {
    text += static_cast<char>(pText->unicode);
  }
}

MenuScreen::Choice MenuScreen::draw() {
  Choice choice = NONE;
  drawCard();
  drawCentered("Stockopoly", 165.f, 110, sf::Color::White);
  drawCentered("2-4 players - classic board with a stock market", 330.f, 30,
               TEXT_COLOR);
  drawField(NAME, "Your name", 400.f);

  if (joining) {
    drawField(HOST, "Host address", 470.f);
    drawField(CODE, "Room code", 540.f);
    if (clicked(connectButton) && !name.empty() && !host.empty() &&
        !code.empty()) {
      choice = JOIN;
    }
    if (clicked(backButton)) {
      joining = false;
      active = NAME;
    }
  } else {
    if (clicked(createButton) && !name.empty()) {
      choice = CREATE;
    }
    if (clicked(joinButton)) {
      joining = true;
      active = HOST;
    }
    if (clicked(debugButton)) {
      choice = DEBUG;
    }
  }
  drawCentered(status, 700.f, 28, TEXT_COLOR);
  mouseWasDown = sf::Mouse::isButtonPressed(sf::Mouse::Button::Left);
  return choice;
}

void MenuScreen::setStatus(const std::string &newStatus) { status = newStatus; }

std::string MenuScreen::getName() const { return name; }

std::string MenuScreen::getHost() const { return host; }

std::string MenuScreen::getCode() const { return code; }

void MenuScreen::drawCard() {
  sf::RectangleShape panel({810.f, 160.f});
  panel.setPosition({195.f, 150.f});
  panel.setFillColor(PANEL_COLOR);
  panel.setOutlineThickness(4.f);
  panel.setOutlineColor(sf::Color::Black);
  window.draw(panel);
}

void MenuScreen::drawField(Field field, const std::string &label, float y) {
  sf::RectangleShape box({FIELD_WIDTH, FIELD_HEIGHT});
  box.setPosition({CENTER_X - 60.f, y});
  box.setFillColor(sf::Color::White);
  box.setOutlineThickness(field == active ? 3.f : 1.f);
  box.setOutlineColor(field == active ? PANEL_COLOR : TEXT_COLOR);
  window.draw(box);

  sf::Vector2f mouse = window.mapPixelToCoords(sf::Mouse::getPosition(window));
  if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Left) &&
      box.getGlobalBounds().contains(mouse)) {
    active = field;
  }

  sf::Text labelText(font, label, 28);
  labelText.setFillColor(TEXT_COLOR);
  labelText.setPosition({CENTER_X - 290.f, y + 6.f});
  window.draw(labelText);

  sf::Text value(font, textOf(field) + (field == active ? "_" : ""), 28);
  value.setFillColor(sf::Color::Black);
  value.setPosition({CENTER_X - 50.f, y + 6.f});
  window.draw(value);
}

void MenuScreen::drawCentered(const std::string &text, float y,
                              unsigned int size, sf::Color color) {
  sf::Text label(font, text, size);
  label.setFillColor(color);
  sf::FloatRect bounds = label.getLocalBounds();
  label.setPosition({CENTER_X - bounds.size.x / 2.f - bounds.position.x, y});
  window.draw(label);
}

std::string &MenuScreen::textOf(Field field) {
  if (field == HOST) {
    return host;
  }
  if (field == CODE) {
    return code;
  }
  return name;
}

bool MenuScreen::clicked(Button &button) {
  button.update(window);
  button.render(window);
  return button.ispressed() && !mouseWasDown;
}
