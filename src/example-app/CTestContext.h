#pragma once

#ifndef CTESTCONTEXT_H
#define CTESTCONTEXT_H

#include "CHFSOClient.h"

class CSimClock;
class CSimNetwork;
class CSimUdpBlaster;


namespace funcscrew::HFSO {
  class CHFSOClient;
  class CSimHFSOClient;
}

using namespace funscrew::HFSO;


#ifndef DEL
#define DEL(x) if(x) { delete(x); x = nullptr; }
#endif


namespace HFSO::Tests
{
  class CSimHFSOEndpoint;

  // ====================================================================================================================================
  struct CSetupOptions {
    CPlayer P1;        // NOTE: This is the local player for client 1, and remote player for client 2
    CPlayer P2;

    ///// <summary>
    ///// Should all clients use the same clock?
    ///// Different clocks are used in test cases where we want to show that we can still sync if one or more clients are lagging behind.
    ///// </summary>
    //bool UseSameClock = true;

    CClientOptions ClientOptions;
  };

  // ====================================================================================================================================
  enum class EMsgDir : uint8_t {
    Invalid = 0,
    Send,
    Receive
  };

  // ====================================================================================================================================
  struct CTestContext {
    ~CTestContext();

    CSimNetwork* Network = nullptr;

    // NOTE: Eventually these will become arrays when we try testing with more than two players.
    // bool UseSameClock = false;
    CSimClock* Clock1 = nullptr;
    CSimUdpBlaster* Blaster1 = nullptr;

    // CSimClock* Clock2 = nullptr;
    CSimUdpBlaster* Blaster2 = nullptr;

    CSimHFSOClient* Client1 = nullptr;
    CSimHFSOClient* Client2 = nullptr;

    CSimHFSOClient* AllClients[2];
    uint32_t ClientCount = 2;

    int LastFrame = -1;

    size_t InputDataSize;
    size_t TotalInputDataSize = 0;
    uint8_t* InputData = nullptr;


    // --------------------------------------------------------------------------------------------------------------------------
    /// <summary>
    /// Makes sure that all endpoints + clients are correctly disconnected.
    /// </summary>
    void CheckDisconnectIsOK();

    // --------------------------------------------------------------------------------------------------------------------------
    /// <param name="setInputs">Callback for each frame and player so their inputs for the frame can be set.  Args are: input data, player index, currentTime</param>
    void RunGame(int totalTime, std::function<void(uint8_t*, int, int)>* setInputs);
    void RunGame(int totalTime) { RunGame(totalTime, nullptr); }

    void RunStep(int interval, std::function<void(uint8_t*, int, int)>* setInputs);

    bool RunFrame(CHFSOClient* client);

    void StartAll();

    /// <summary>
    /// The simulation will run until the message of the given type is encountered on the given endpoint.
    /// If maxTime elapses, then an exception will be thrown.
    /// </summary>
    /// <returns>
    /// The number of milliseconds that have actually passed.
    /// </returns>
    int RunUntilMessage(CSimHFSOEndpoint* target, EMsgDir dir, EMsgType msgType, int maxTime, bool throwOnTimeout = true);

    /// <summary>
    /// The next message of given type on given endpoint will be deliberately stuffed on receive.
    /// This is used to simulate dropped packets.
    /// The message will be stuffed nTimes!
    /// </summary>
    /// <param name="nTimes">The number of times to stuff the message.  Set to -1 to stuff an unlimited number of times.</param>
    void CancelNextMsg(CSimHFSOEndpoint* target, EMsgType msgType, int nTimes);
  };

  //void InitTests();
  //void SetupTestContext(CTestContext& context, const CSetupOptions& setupOps);
  //void SetupDefaultTestContext(CTestContext& context, CSetupOptions& ops);

  //// TEST CASES:
  //void CanTimeoutOnConnect();
  //void CanConnectClients();
  //void CanManuallyDisconnectClient();
}



#endif