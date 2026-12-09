#pragma once

class TestServer {
public:
  bool runAllTests();

  bool testHelloAndVersion();
  bool testJoinLobbyAndFullRoom();
  bool testStartBroadcastsState();
  bool testActionsBroadcastOrReject();
  bool testMarketOpenBurstTicks();
  bool testDisconnectRejoinAndHandoff();
  bool testLeaveReindexesBeforeStart();
  bool testRoundLimitEndsGame();
  bool testHotSeatAndBots();
  bool testRulesThroughServer();
  bool testAuctionAndTrade();
  bool testSellProperty();
  bool testCardText();
};
