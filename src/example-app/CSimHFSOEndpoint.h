#pragma once

#ifndef CSIMHFSO_ENDPOINT_H
#define CSIMHFSO_ENDPOINT_H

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

  protected:
    virtual void SendMsg(CMsg* msg) override;

  private:

  };
}

#endif