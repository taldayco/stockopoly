#pragma once
#include "Game.h"

#include <nlohmann/json.hpp>
#include <optional>
#include <string>

using Json = nlohmann::json;

std::optional<Json> parseMessage(const std::string &text);
std::string serializeMessage(const Json &message);
std::string getType(const Json &message);

Json makeError(const std::string &code, const std::string &text);

std::string getString(const Json &message, const std::string &key,
                      const std::string &fallback = "");
int getInt(const Json &message, const std::string &key, int fallback = 0);
bool getBool(const Json &message, const std::string &key,
             bool fallback = false);

ActionArgs argsFromJson(const Json &args);
