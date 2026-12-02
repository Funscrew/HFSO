#include "NetworkTests.h"
#include "CSimUdpBlaster.h"

#include "drewCo.Logging.hpp"
#include "CHFSOClient.h"
#include "CSimHFSOEndpoint.h"

using namespace drewCo::Logging;
using namespace funscrew::HFSO;

const int RNG_SEED_1 = 12345;
const int RNG_SEED_2 = 67890;


namespace HFSO::Tests
{
  // ----------------------------------------------------------------------------------------------------------------
  template <typename T>
  void AssertEqual(T l, T r) {
    if (l != r) {
      throw std::runtime_error("Values are not equal!");
    }
  }

  // ----------------------------------------------------------------------------------------------------------------
  template <typename T>
  void AssertNotEqual(T l, T r) {
    if (l == r) {
      throw std::runtime_error("Values are equal!");
    }
  }

  // ----------------------------------------------------------------------------------------------------------------
  template <typename T>
  void AssertNotNull(T* instance) {
    if (instance == nullptr) {
      throw std::runtime_error("Instance is not null!");
    }
  }

  // ----------------------------------------------------------------------------------------------------------------
  template <typename T>
  void AssertNull(T* instance) {
    if (instance != nullptr) {
      throw std::runtime_error("Instance is null!");
    }
  }

  // ----------------------------------------------------------------------------------------------------------------
  template <typename T>
  void AssertGreaterThan(T val1, T val2) { 
    if (val1 <= val2) { 
      throw std::runtime_error("val1 is not greater than val2!");
    }
  }

  // ----------------------------------------------------------------------------------------------------------------
  template <typename T>
  void AssertLessThan(T val1, T val2) {
    if (val1 >= val2) {
      throw std::runtime_error("val1 is not less than val2!");
    }
  }

  // ----------------------------------------------------------------------------------------------------------------
  void AssertTrue(bool value) {
    if (!value) {
      throw std::runtime_error("Value is not true!");
    }
  }

  // ----------------------------------------------------------------------------------------------------------------
  void AssertFalse(bool value) {
    if (value) {
      throw std::runtime_error("Value is not false!");
    }
  }

  // ----------------------------------------------------------------------------------------------------------------
  void AssertFail(std::string msg) {
    throw std::runtime_error(msg.data());
  }

  // ----------------------------------------------------------------------------------------------------------------
  // NOTE: This must be run before ALL tests.
  void InitTests() {
    //int initOK = Platform::InitSockets();
    //if (!initOK) { throw std::runtime_error("Could not initialize sockets!"); }
  }

  // ----------------------------------------------------------------------------------------------------------------
  void ForcedDisconnectWorksIfNoDisconnectOrACKAreReceived() {
  AssertFail("finish me!");
  }

  // ----------------------------------------------------------------------------------------------------------------
  // This shows that even if an ACK signal is lost, it will get resent.
  void DisconnectACKSignalsAreResentIfLost()  {

    CSetupOptions ops;
    CTestContext context;
    SetupDefaultTestContext(context, ops);

    context.StartAll();
    context.RunGame(1000);

    AssertEqual(EClientState::Active, context.Client1->State());
    AssertEqual(EClientState::Active, context.Client2->State());

    auto r1 = (CSimHFSOEndpoint*)context.Client1->GetRemote();
    auto r2 = (CSimHFSOEndpoint*)context.Client2->GetRemote();

    context.CancelNextMsg(r1, EMsgType::DisconnectAck, 1);
    int elapsed = context.RunUntilMessage(r1, EMsgDir::Receive, EMsgType::DisconnectAck, 1000);
    AssertNotEqual(-1, elapsed);

  }

  // ----------------------------------------------------------------------------------------------------------------
  // Shows that we can still disconnect even if the disconnect / ACK messages are blocked / lost by accident.
  void DisconnectSignalsAreResentIfLost() 
  {
    CSetupOptions ops;
    CTestContext context;
    SetupDefaultTestContext(context, ops);

    context.StartAll();
    context.RunGame(1000);

    AssertEqual(EClientState::Active, context.Client1->State());
    AssertEqual(EClientState::Active, context.Client2->State());

    auto c1 = context.Client1;
    auto c2 = context.Client2;
    auto r1 = (CSimHFSOEndpoint*)c1->GetRemote();
    auto r2 = (CSimHFSOEndpoint*)c2->GetRemote();


    // Even tho the first message is cancelled, it will eventually resend.
    context.CancelNextMsg(r2, EMsgType::Disconnect, 1);
    r1->Disconnect(EDisconnectReason::Normal);

    int elapsed = context.RunUntilMessage(r2, EMsgDir::Receive, EMsgType::Disconnect, 500);

    // Show that the disconnect message was sent twice.
    auto h1 = r1->GetSentMessage(EMsgType::Disconnect);
    auto h2 = r1->GetSentMessage(EMsgType::Disconnect, h1->Time);

    // And received once.....
    auto h3 = r2->GetReceivedMessage(EMsgType::Disconnect);
    auto h4 = r2->GetReceivedMessage(EMsgType::Disconnect, h3->Time);

    AssertNotNull(h3);
    AssertNull(h4);

    AssertGreaterThan(h3->Time, h2->Time);
  }


  // ----------------------------------------------------------------------------------------------------------------
  // Shows that we can manually disconnect a client, messages are exchanged as expected, and so on. 
  void CanManuallyDisconnectClient() {
    CSetupOptions ops;
    CTestContext context;
    SetupDefaultTestContext(context, ops);

    context.StartAll();
    context.RunGame(1000);

    AssertEqual(EClientState::Active, context.Client1->State());
    AssertEqual(EClientState::Active, context.Client2->State());

    auto c1 = context.Client1;
    auto c2 = context.Client2;
    auto r1 = (CSimHFSOEndpoint*)c1->GetRemote();
    auto r2 = (CSimHFSOEndpoint*)c2->GetRemote();

    // Client 1 does a manual disconnect.  Its remote should also disconnect:
    auto disconnectTime = context.Client1->Now();
    r1->Disconnect(EDisconnectReason::Normal);

    // Now we will run for some amount of time...
    context.RunGame(1000);

    auto dSend = r1->GetSentMessage(EMsgType::Disconnect);
    auto dAck = r1->GetReceivedMessage(EMsgType::DisconnectAck);

    // Show that the disconnect ack was in fact sent!
    auto ackSend = r2->GetSentMessage(EMsgType::DisconnectAck);

    // Show that we sent the disconnect message, and that it was sent at a certain time....
    AssertTrue(dSend->Time >= disconnectTime);
    AssertTrue(dSend->Time < dAck->Time);
    AssertTrue(ackSend->Time < dAck->Time);

    AssertEqual(EEndpointState::Available, r1->State());
    AssertEqual(EEndpointState::Available, r2->State());

    AssertEqual(EClientState::Complete, c1->State());
    AssertEqual(EClientState::Complete, c2->State());

  }

  // ----------------------------------------------------------------------------------------------------------------
  // This shows that attempting to connect to a remote will fail after a certain amount of time.
  // The client will send out an event when this happens.
  void CanTimeoutOnConnect()
  {
    CSetupOptions ops;
    CTestContext context;
    SetupDefaultTestContext(context, ops);

    const int INIT_TIME = 100;

    // We will start client 1, but not client 2.
    auto c1 = context.Client1;

    c1->Start();
    auto local = c1->GetPlayer(0);
    auto remote = c1->GetPlayer(1);
    AssertTrue(local->IsLocalPlayer());
    AssertTrue(remote->IsRemotePlayer());

    context.RunGame(INIT_TIME);

    AssertEqual(EClientState::Starting, c1->State());

    // Lambda style!
    bool hasActiveState = false;
    bool hasCompleteState = false;
    c1->OnStateChanged.Add([&hasActiveState, &hasCompleteState](void* sender, CClientStateChangedArgs& args) {
      if (args.NewState == EClientState::Complete)
      {
        hasCompleteState = true;
      }
      else if (args.NewState == EClientState::Active)
      {
        hasActiveState = false;
      }
      });

    // Run it for the tiemout period.  We should get an event for when this happens.
    context.RunGame(ops.ClientOptions.ConnectTimeout);

    // We should have never transitioned to an active state, but should not be in a complete state.
    AssertFalse(hasActiveState);
    AssertTrue(hasCompleteState);

    // The endpoints should be listed as available!
    AssertEqual(EEndpointState::Available, local->State());
    AssertEqual(EEndpointState::Available, remote->State());

    // The client is no longer trying to connect or anything.  We are turned off!
    AssertEqual(EClientState::Complete, c1->State());
  }



  // ----------------------------------------------------------------------------------------------------------------
  void CanConnectClients() {

    CSetupOptions ops;
    CTestContext context;
    SetupDefaultTestContext(context, ops);

    context.StartAll();

    // run a loop....
    context.RunGame(100);

    // Now we have to make sure that the clients are actually connected.....
    auto c1 = context.Client1;
    EClientState s1 = c1->State();
    AssertEqual(s1, EClientState::Active);

    auto c2 = context.Client2;
    EClientState s2 = c2->State();
    AssertEqual(s2, EClientState::Active);


    // Show that the endpoints in the clients are listed as connected:
    auto c1Count = c1->PlayerCount();
    AssertEqual(2, c1Count);
    for (size_t i = 0; i < c1Count; i++)
    {
      auto ep = c1->GetPlayer(i);
      AssertNotNull(ep);
      AssertEqual(EEndpointState::Connected, ep->State());
    }

    auto c2Count = c2->PlayerCount();
    AssertEqual(2, c2Count);
    for (size_t i = 0; i < c1Count; i++)
    {
      auto ep = c2->GetPlayer(i);
      AssertNotNull(ep);
      AssertEqual(EEndpointState::Connected, ep->State());
    }
  }

  // ----------------------------------------------------------------------------------------------------------------
  void SetupDefaultTestContext(CTestContext& context, CSetupOptions& ops)
  {
    // Add local + remote player....
    CPlayer local;
    local.IsLocal = true;
    local.Name = "Screwie";
    local.PlayerIndex = 0;
    local.Host = "127.0.0.1";
    local.Port = 5000;

    CPlayer remote;
    remote.IsLocal = false;
    remote.Name = "Dave";
    remote.PlayerIndex = 1;
    remote.Host = "127.0.0.1";
    remote.Port = 5001;

    CSetupOptions useOps;
    useOps.P1 = local;
    useOps.P2 = remote;
    useOps.ClientOptions.MaxPlayers = 2;
    useOps.ClientOptions.InputDataSize = 5;

    ops = useOps;

    SetupTestContext(context, ops);
  }

  // ----------------------------------------------------------------------------------------------------------------
  void SetupTestContext(CTestContext& context, const CSetupOptions& setupOps)
  {
    CClientOptions ops = setupOps.ClientOptions;
    //ops.MaxPlayers = setupOps.PlayerCount;
    //ops.InputDataSize = 5;        // This is default input size for FBNEO.

    auto clock = new CSimClock();
    context.Network = new CSimNetwork(clock);

    // context.UseSameClock = setupOps.UseSameClock;
    context.Clock1 = clock;
    context.Blaster1 = new CSimUdpBlaster(setupOps.P1.Port, context.Clock1, context.Network);
    context.Client1 = new CSimHFSOClient(ops, context.Blaster1, RNG_SEED_1);

    // TODO: A setup option to use different clocks:
    // context.Clock2 = context.UseSameClock ? context.Clock1 : new CSimClock();
    context.Blaster2 = new CSimUdpBlaster(setupOps.P2.Port, clock, context.Network);
    context.Client2 = new CSimHFSOClient(ops, context.Blaster2, RNG_SEED_2);

    context.AllClients[0] = context.Client1;
    context.AllClients[1] = context.Client2;

    // Now add the players:
    {
      CPlayer lp = setupOps.P1;
      lp.IsLocal = true;

      CPlayer rp = setupOps.P2;
      rp.IsLocal = false;


      auto local = new CSimHFSOEndpoint(lp, context.Client1, context.Blaster1);
      auto remote = new CSimHFSOEndpoint(rp, context.Client1, context.Blaster1);
      context.Client1->AddPlayer(local);
      context.Client1->AddPlayer(remote);
    }

    {
      CPlayer lp = setupOps.P2;
      lp.IsLocal = true;

      CPlayer rp = setupOps.P1;
      rp.IsLocal = false;

      auto local = new CSimHFSOEndpoint(lp, context.Client2, context.Blaster2);
      auto remote = new CSimHFSOEndpoint(rp, context.Client2, context.Blaster2);

      context.Client2->AddPlayer(local);
      context.Client2->AddPlayer(remote);
    }


  }

}
