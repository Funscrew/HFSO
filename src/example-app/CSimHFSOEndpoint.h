#pragma once

#ifndef CSIMHFSO_ENDPOINT_H
#define CSIMHFSO_ENDPOINT_H

#include <tuple>
#include <vector>
#include <map>

#include "CHFSOEndpoint.h"

using namespace funscrew::HFSO;

namespace HFSO::Tests
{
  class CSimHFSOEndpoint : public CHFSOEndpoint
  {
  public:

    CSimHFSOEndpoint(CPlayer& data_, CHFSOClient* parent_, IUdpBlaster* udp_);
    virtual void OnMessage(const CMsg* msg, size_t msgSize, const sockaddr_in& from) override;

    CMsg LastSentMessage;
    CMsg LastReceivedMessage;
    CMsg LastCancelledMessage;

    void SetReceiveMsgCancel(EMsgType type, int nTimes);

  protected:
    virtual void SendMsg(CMsg* msg) override;

  private:

    /// <summary>
    /// Messages + counts that we will stuff on receive.
    /// </summary>
    std::map<EMsgType, int> _ToCancel;
  };
}

#endif