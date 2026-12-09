#pragma once

class TestClient {
public:
  bool runAllTests();

  bool testSessionJoinsAndReceivesState();
  bool testSessionRejectedAndError();
  bool testViewSurvivesJson();
  bool testReplayDrivesSession();
  bool testOfflineHostHotSeat();
  bool testSessionPlaysOverTcp();
};
