#include "Message.h"

#include "Protocol.h"

std::optional<Json> parseMessage(const std::string &text) {
  // false turns off exceptions so garbage from the network can never throw
  Json message = Json::parse(text, nullptr, false);
  if (message.is_discarded() || !message.is_object()) {
    return std::nullopt;
  }
  if (!message.contains("type") || !message["type"].is_string()) {
    return std::nullopt;
  }
  return message;
}

std::string serializeMessage(const Json &message) { return message.dump(); }

std::string getType(const Json &message) { return getString(message, "type"); }

Json makeError(const std::string &code, const std::string &text) {
  Json error;
  error["type"] = MSG_ERROR;
  error["code"] = code;
  error["message"] = text;
  return error;
}

std::string getString(const Json &message, const std::string &key,
                      const std::string &fallback) {
  if (!message.is_object() || !message.contains(key) ||
      !message[key].is_string()) {
    return fallback;
  }
  return message[key].get<std::string>();
}

int getInt(const Json &message, const std::string &key, int fallback) {
  if (!message.is_object() || !message.contains(key) ||
      !message[key].is_number_integer()) {
    return fallback;
  }
  return message[key].get<int>();
}

bool getBool(const Json &message, const std::string &key, bool fallback) {
  if (!message.is_object() || !message.contains(key) ||
      !message[key].is_boolean()) {
    return fallback;
  }
  return message[key].get<bool>();
}

ActionArgs argsFromJson(const Json &args) {
  ActionArgs result;
  result.symbol = getString(args, "symbol");
  result.quantity = getInt(args, "quantity");
  result.spaceIndex = getInt(args, "spaceIndex", -1);
  result.otherSpaceIndex = getInt(args, "otherSpaceIndex", -1);
  result.targetSeat = getInt(args, "targetSeat", -1);
  result.amount = getInt(args, "amount");
  return result;
}
