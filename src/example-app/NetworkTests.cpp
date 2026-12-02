#include "NetworkTests.h"
#include "Check.hpp"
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
  // NOTE: This must be run before ALL tests.
  void InitTests() {
    //int initOK = Platform::InitSockets();
    //if (!initOK) { throw std::runtime_error("Could not initialize sockets!"); }
  }

  // ----------------------------------------------------------------------------------------------------------------
  void ForcedDisconnectWorksIfNoDisconnectSignalsAreReceived()
  {
    // Client 2 never receives the disconnect signal.
    // Client 1 will forcibly disconnect, and Client 2 will experience an idle timeout / forcibly disconnect.
    CTestContext context;
    SetupAndStartContext(context);

    auto r1 = (CSimHFSOEndpoint*)context.Client1->GetRemote();
    auto r2 = (CSimHFSOEndpoint*)context.Client2->GetRemote();

    context.CancelNextMsg(r2, EMsgType::Disconnect, UNLIMITED);
    r1->Disconnect(EDisconnectReason::Normal);

    context.RunGame(DEFAULT_IDLE_TIMEOUT * 1.1);

    auto dMsg = r2->GetReceivedMessage(EMsgType::Disconnect);
    CheckNull(dMsg);

    const auto disconnectReason = r1->DisconnectReason();
    CheckEqual(disconnectReason, EDisconnectReason::DisconnectTimeout);

    const auto idleReason = r2->DisconnectReason();
    CheckEqual(idleReason, EDisconnectReason::IdleTimeout);

    context.VerifyDisconnectStates();
  }

  // ----------------------------------------------------------------------------------------------------------------
  void ForcedDisconnectWorksIfNoDisconnectACKsAreReceived()
  {
    // Client 1 doesn't receive any ACKs on disconnect.
    // It will simply time out and forcibly disconnect in these cases.
    CTestContext context;
    SetupAndStartContext(context);

    auto r1 = (CSimHFSOEndpoint*)context.Client1->GetRemote();
    auto r2 = (CSimHFSOEndpoint*)context.Client2->GetRemote();

    context.CancelNextMsg(r1, EMsgType::DisconnectAck, 100);
    r1->Disconnect(EDisconnectReason::Normal);

    // I think that we can add some listeners for disconnects here....
    bool r1DisconnectTimeout = false;
    r1->OnStateChanged.Add([&r1DisconnectTimeout, &r1](void* sender, CEndpointStateChangedArgs& args) {
      if (args.NewState == EEndpointState::Disconnected) {
        r1DisconnectTimeout = r1->DisconnectReason() == EDisconnectReason::DisconnectTimeout;
      }
      });

    bool r2NormalDisconnect = false;
    r2->OnStateChanged.Add([&r2NormalDisconnect, &r2](void* sender, CEndpointStateChangedArgs& args) {
      if (args.NewState == EEndpointState::Disconnected) {
        r2NormalDisconnect = r2->DisconnectReason() == EDisconnectReason::Normal;
      }
      });

    // Run the sim for a while and show that we never got any ACKS, and forcibly disconnected.
    int elapsed = context.RunUntilMessage(r1, EMsgDir::Receive, EMsgType::DisconnectAck, DEFAULT_DISCONNECT_TIMEOUT * 2, false);
    CheckEqual(elapsed, -1);

    // Make sure that the correct disconnect things happened on both clients.
    CheckTrue(r1DisconnectTimeout);
    CheckTrue(r2NormalDisconnect);

    context.VerifyDisconnectStates();
  }

  // ----------------------------------------------------------------------------------------------------------------
  // This shows that even if an ACK signal is lost, it will get resent.
  void DisconnectACKSignalsAreResentIfLost() {

    CTestContext context;
    SetupAndStartContext(context);

    auto r1 = (CSimHFSOEndpoint*)context.Client1->GetRemote();
    auto r2 = (CSimHFSOEndpoint*)context.Client2->GetRemote();

    context.CancelNextMsg(r1, EMsgType::DisconnectAck, 1);

    r1->Disconnect(EDisconnectReason::Normal);

    int elapsed = context.RunUntilMessage(r1, EMsgDir::Receive, EMsgType::DisconnectAck, 1000);
    CheckNotEqual(-1, elapsed);

    // If we got this far, then we got the second disconnect message!
    // We will just run the sim for a while longer to let the rest of the disconnect stuff clear up.
    context.RunGame(DEFAULT_DISCONNECT_TIMEOUT * 1.1);

    context.VerifyDisconnectStates();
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

    const auto client1State = context.Client1->State();
    CheckEqual(EClientState::Active, client1State);

    const auto client2State = context.Client2->State();
    CheckEqual(EClientState::Active, client2State);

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

    CheckNotNull(h3);
    CheckNull(h4);

    CheckGreaterThan(h3->Time, h2->Time);
  }


  // ----------------------------------------------------------------------------------------------------------------
  // Shows that we can manually disconnect a client, messages are exchanged as expected, and so on. 
  void CanManuallyDisconnectClient() {
    CSetupOptions ops;
    CTestContext context;
    SetupDefaultTestContext(context, ops);
    context.StartAll();
    context.RunGame(1000);

    const auto client1State = context.Client1->State();
    CheckEqual(EClientState::Active, client1State);

    const auto client2State = context.Client2->State();
    CheckEqual(EClientState::Active, client2State);

    auto c1 = context.Client1;
    auto c2 = context.Client2;
    auto r1 = (CSimHFSOEndpoint*)c1->GetRemote();
    auto r2 = (CSimHFSOEndpoint*)c2->GetRemote();

    // Client 1 does a manual disconnect.  Its remote should also disconnect:
    auto disconnectTime = context.Client1->Now();
    r1->Disconnect(EDisconnectReason::Normal);

    // Now we will run for some amount of time...
    // This should be enough for everything to disconnect cleanly...
    context.RunGame(DEFAULT_DISCONNECT_TIMEOUT * 1.1);

    auto dSend = r1->GetSentMessage(EMsgType::Disconnect);
    auto dAck = r1->GetReceivedMessage(EMsgType::DisconnectAck);

    // Show that the disconnect ack was in fact sent!
    auto ackSend = r2->GetSentMessage(EMsgType::DisconnectAck);

    // Show that we sent the disconnect message, and that it was sent at a certain time....
    CheckTrue(dSend->Time >= disconnectTime);
    CheckTrue(dSend->Time < dAck->Time);
    CheckTrue(ackSend->Time < dAck->Time);


    context.VerifyDisconnectStates();

  }

  // ----------------------------------------------------------------------------------------------------------------
  void SetupAndStartContext(CTestContext& context)
  {
    CSetupOptions ops;
    SetupDefaultTestContext(context, ops);
    context.StartAll();
    context.RunGame(1000);

    const auto client1State = context.Client1->State();
    CheckEqual(EClientState::Active, client1State);

    const auto client2State = context.Client2->State();
    CheckEqual(EClientState::Active, client2State);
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
    const bool isLocalPlayer = local->IsLocalPlayer();
    CheckTrue(isLocalPlayer);

    const bool isRemotePlayer = remote->IsRemotePlayer();
    CheckTrue(isRemotePlayer);

    context.RunGame(INIT_TIME);

    const auto startingState = c1->State();
    CheckEqual(EClientState::Starting, startingState);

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
    CheckFalse(hasActiveState);
    CheckTrue(hasCompleteState);

    // The endpoints should be listed as available!
    const auto localState = local->State();
    CheckEqual(EEndpointState::Available, localState);

    const auto remoteState = remote->State();
    CheckEqual(EEndpointState::Available, remoteState);

    // The client is no longer trying to connect or anything.  We are turned off!
    const auto finalState = c1->State();
    CheckEqual(EClientState::Complete, finalState);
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
    CheckEqual(s1, EClientState::Active);

    auto c2 = context.Client2;
    EClientState s2 = c2->State();
    CheckEqual(s2, EClientState::Active);


    // Show that the endpoints in the clients are listed as connected:
    auto c1Count = c1->PlayerCount();
    CheckEqual(2, c1Count);
    for (size_t i = 0; i < c1Count; i++)
    {
      auto ep = c1->GetPlayer(i);
      CheckNotNull(ep);
      const auto state = ep->State();
      CheckEqual(EEndpointState::Connected, state);
    }

    auto c2Count = c2->PlayerCount();
    CheckEqual(2, c2Count);
    for (size_t i = 0; i < c1Count; i++)
    {
      auto ep = c2->GetPlayer(i);
      CheckNotNull(ep);
      const auto state = ep->State();
      CheckEqual(EEndpointState::Connected, state);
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
