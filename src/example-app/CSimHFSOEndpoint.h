#pragma once

#ifndef CSIMHFSO_ENDPOINT_H
#define CSIMHFSO_ENDPOINT_H

#include <tuple>
#include <vector>
#include <map>

#include "CHFSOEndpoint.h"

using namespace funscrew::HFSO;

// struct CLoggedMsg;

constexpr uint16_t QUEUE_SIZE = 2048;

/// <summary>
/// Keep logged messages for this amount of time....
/// </summary>
constexpr int MAX_QUEUE_TIME = 2000;

namespace HFSO::Tests
{
  // ==================================================================================================
  struct CMsgHistory
  {
    int Time;
    CMsg Msg;
  };

  // ==================================================================================================
  class CSimHFSOEndpoint : public CHFSOEndpoint
  {
  public:

    CSimHFSOEndpoint(CPlayer& data_, CHFSOClient* parent_, IUdpBlaster* udp_);
    virtual void OnMessage(const CMsg* msg, size_t msgSize, const sockaddr_in& from) override;

    CMsg LastSentMessage;
    CMsg LastReceivedMessage;
    CMsg LastCancelledMessage;

    void SetReceiveMsgCancel(EMsgType type, int nTimes);


   const CMsgHistory* GetSentMessage(EMsgType type);
   const CMsgHistory* GetSentMessage(EMsgType type, int afterTime);
   const CMsgHistory* GetReceivedMessage(EMsgType type);
   const CMsgHistory* GetReceivedMessage(EMsgType type, int afterTime);

  protected:
    virtual void SendMsg(CMsg* msg) override;

  private:

    /// <summary>
    /// Messages + counts that we will stuff on receive.
    /// </summary>
    std::map<EMsgType, int> _ToCancel;

    /// <summary>
    /// The time that the last message was received.
    /// </summary>
    int LastSendTime= 0;
    int LastReceiveTime = 0;


    EZQ<CMsgHistory, QUEUE_SIZE> SentMessages;
    EZQ<CMsgHistory, QUEUE_SIZE> ReceivedMessages;
    EZQ<CMsgHistory, QUEUE_SIZE> CancelledMessages;

    void AddMessageToHistory(EZQ<CMsgHistory, QUEUE_SIZE>& queue, CMsg& msg);
    const CMsgHistory* FindInHistory(EZQ<CMsgHistory, QUEUE_SIZE>& queue, EMsgType type, int afterTime);
  };

}

#endif