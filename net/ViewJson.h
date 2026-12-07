#pragma once
#include "GameView.h"
#include "Message.h"

#include <vector>

Json viewToJson(const GameView &view);
GameView viewFromJson(const Json &json);

Json eventToJson(const GameEvent &event);
GameEvent eventFromJson(const Json &json);

Json eventsToJson(const std::vector<GameEvent> &events);
std::vector<GameEvent> eventsFromJson(const Json &json);
