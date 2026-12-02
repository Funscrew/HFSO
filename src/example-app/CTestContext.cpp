#include "CTestContext.h";
#include "CSimHFSOEndpoint.h";
#include "drewCo.Logging.hpp";

#include "Check.hpp"

using namespace HFSO::Tests;
using namespace drewCo::Logging;

// ----------------------------------------------------------------------------------------------------------------
void CTestContext::StartAll() {
  Client1->Start();

  // NOTE: We could add some kind of start delay here too?  What would we be testing with that setup...?
  Client2->Start();
}


// ----------------------------------------------------------------------------------------------------------------
const int TIME_INTERVAL = 1;
void  CTestContext::RunGame(int totalTime, std::function<void(uint8_t*, int, int)>* setInputs)
{
  for (int curTime = 0; curTime < totalTime; curTime++)
  {
    RunStep(TIME_INTERVAL, setInputs);
  }
}


// ----------------------------------------------------------------------------------------------------------------
const int FRAME_INTERVAL = 16;
void CTestContext::RunStep(int interval, std::function<void(uint8_t*, int, int)>* setInputs)
{
  // NOTE: We have to do something about when there are different clocks.....
  Clock1->AddTime(interval);
  int curTime = Clock1->GetTime();

  //if (ReplayAppliance != null)
  //{
  //  ReplayAppliance.Update();
  //}

  if (curTime % FRAME_INTERVAL == 0)
  {
    // This is where a normal game frame would be processed.
    // TODO: I want to change the inputs per frame.  Data doesn't matter, just that it can be exchanged.
    // int len = ;  // HINT: (Client1 + Client2).Count;
    for (int clientIndex = 0; clientIndex < ClientCount; clientIndex++)
    {
      auto client = AllClients[clientIndex];

      if (setInputs)
      {
        (*setInputs)(nullptr, 1, 2); //  (InputBuffers[clientIndex], client.GetLocalPlayer().PlayerIndex, curTime);
      }

      RunFrame(client); //, clientIndex, TotalInputDataSize);

      ++LastFrame;
    }

  }
  else
  {
    // TODO: A proper idle() function.....    (see Program.cs for example)
    // This is where we would send out the player inputs and so on....
    for (int j = 0; j < ClientCount; j++)
    {
      auto c = AllClients[j];
      c->Idle();
    }
  }
}


// ------------------------------------------------------------------------------------------------------
bool CTestContext::RunFrame(CHFSOClient* client)
{
  if (!client->IsSynchronizing())
  {
    bool syncOK = client->SyncInput(); ///testInput, INPUT_SIZE, GGPOConsts.MAX_PLAYERS);

    // Tell the client that we have moved ahead one frame.
    if (syncOK)
    {
      client->IncrementFrame();
    }
    return syncOK;
  }

  return false;
}

// ----------------------------------------------------------------------------------------------------------------
int CTestContext::RunUntilMessage(CSimHFSOEndpoint* target, EMsgDir dir, EMsgType msgType, int maxTime, bool throwOnTimeout)
{
  int res = 0;

  // We need to have some kind of listener on that endpoint....
  for (size_t i = 0; i < maxTime; i++)
  {
    RunStep(TIME_INTERVAL, nullptr);
    ++res;

    bool gotMessage = false;
    switch (dir) {
    case EMsgDir::Send:
    {
      gotMessage = (EMsgType)target->LastSentMessage.Header.Type == msgType;
    }
    break;
    case EMsgDir::Receive:
    {
      gotMessage = (EMsgType)target->LastReceivedMessage.Header.Type == msgType;
    }
    break;
    default:
      throw std::runtime_error("Invalid message direction!");
    }

    if (gotMessage) {
      return res;
    }
  }

  constexpr char* ERR_MSG = "Max time elapsed before expected signal was detected!";
  if (throwOnTimeout) {
    throw std::runtime_error(ERR_MSG);
  }
  else {
    Log.Warning(ERR_MSG);
    return -1;
  }
}

// ----------------------------------------------------------------------------------------------------------------
void CTestContext::CancelNextMsg(CSimHFSOEndpoint* target, EMsgType msgType, int nTimes)
{
  target->SetReceiveMsgCancel(msgType, nTimes);
  // throw std::runtime_error("finish me!");
}

// ----------------------------------------------------------------------------------------------------------------
void CTestContext::CheckDisconnectIsOK()
{
  auto r1 = Client1->GetRemote();
  auto r2 = Client2->GetRemote();

  const auto remote1State = r1->State();
  CheckEqual(EEndpointState::Available, remote1State);

  const auto remote2State = r2->State();
  CheckEqual(EEndpointState::Available, remote2State);

  const auto client1FinalState = Client1->State();
  CheckEqual(EClientState::Complete, client1FinalState);

  const auto client2FinalState = Client2->State();
  CheckEqual(EClientState::Complete, client2FinalState);
}

// ----------------------------------------------------------------------------------------------------------------
CTestContext::~CTestContext() {

  DEL(Clock1);
  //if (UseSameClock) {
  //  Clock2 = nullptr;
  //}

  DEL(Network);
  DEL(Blaster1);
  // DEL(Clock2);
  DEL(Blaster2);
  DEL(Client1);
  DEL(Client2);
}

