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
  void SetupTestContext(CTestContext& context, const CSetupOptions& ops);
  void SetupDefaultTestContext(CTestContext& context, CSetupOptions& ops);

  /// <summary>
  /// This will setup a test context, add clients, and run the simulation for 1 second (default);
  /// </summary>
  /// <param name="context"></param>
  /// <returns></returns>
  void SetupAndStartContext(CTestContext& context);

  // TEST CASES:
  void CanTimeoutOnConnect();
  void CanConnectClients();
  void CanManuallyDisconnectClient();

  void DisconnectSignalsAreResentIfLost();

  /// <summary>
  /// If the disconnect signals are lost, the initiating client forcibly disconnects and the other client times out due to inactivity.
  /// </summary>
  void ForcedDisconnectWorksIfNoDisconnectSignalsAreReceived();

  /// <summary>
  /// This shows that we will forcibly disconnect if we don't receive any ACKS after a certain amount of time.
  /// The other client, will operate as normal, sending ACKS until the disconnect period ends.
  /// </summary>
  void ForcedDisconnectWorksIfNoDisconnectACKsAreReceived();

  /// <summary>
  /// Shows that disconnect ACK messages are sent for a period of time during disconnect.
  /// </summary>
  void DisconnectACKSignalsAreResentIfLost();

}