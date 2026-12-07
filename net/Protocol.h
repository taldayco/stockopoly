#pragma once
#include <string>

const int PROTOCOL_VERSION = 1;

const std::string MSG_HELLO = "hello";
const std::string MSG_JOIN_ROOM = "joinRoom";
const std::string MSG_START_GAME = "startGame";
const std::string MSG_ACTION = "action";
const std::string MSG_LEAVE_ROOM = "leaveRoom";

const std::string MSG_WELCOME = "welcome";
const std::string MSG_ROOM_JOINED = "roomJoined";
const std::string MSG_LOBBY = "lobby";
const std::string MSG_STATE = "state";
const std::string MSG_REJECTED = "rejected";
const std::string MSG_ERROR = "error";
const std::string MSG_ROOM_CLOSED = "roomClosed";

const std::string ERR_NEED_HELLO = "NEED_HELLO";
const std::string ERR_VERSION_MISMATCH = "VERSION_MISMATCH";
const std::string ERR_BAD_MESSAGE = "BAD_MESSAGE";
const std::string ERR_NOT_IN_ROOM = "NOT_IN_ROOM";
const std::string ERR_ALREADY_IN_ROOM = "ALREADY_IN_ROOM";
const std::string ERR_WRONG_CODE = "WRONG_CODE";
const std::string ERR_ROOM_FULL = "ROOM_FULL";
const std::string ERR_BAD_TOKEN = "BAD_TOKEN";
const std::string ERR_NOT_HOST = "NOT_HOST";
const std::string ERR_ALREADY_STARTED = "ALREADY_STARTED";
const std::string ERR_NOT_STARTED = "NOT_STARTED";
const std::string ERR_TOO_FEW_PLAYERS = "TOO_FEW_PLAYERS";
const std::string ERR_NOT_YOUR_SEAT = "NOT_YOUR_SEAT";
