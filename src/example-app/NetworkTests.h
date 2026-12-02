// These tests are here to help develop the clients by using simulated UPD/TCP components.
#pragma once

#include <functional>

#include "drewCo.Logging.hpp"
#include "CHFSOClient.h"
#include "CTestContext.h"

class CSimClock;
class CSimUdpBlaster;

using namespace funscrew::HFSO;

class CSimNetwork;



namespace HFSO::Tests
{

  void InitTests();
  void SetupTestContext(CTestContext& context, const CSetupOptions& setupOps);
  void SetupDefaultTestContext(CTestContext& context, CSetupOptions& ops);

  // TEST CASES:
  void CanTimeoutOnConnect();
  void CanConnectClients();
  void CanManuallyDisconnectClient();

  // Disconnect logic stuff.....
  void DisconnectSignalsAreResentIfLost();
  void ForcedDisconnectWorksIfNoDisconnectOrACKAreReceived();
  void DisconnectACKSignalsAreResentIfLost();

}