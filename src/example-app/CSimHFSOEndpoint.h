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
    virtual void OnMessage(const CMsg* msg, size_t msgSize, const sockaddr_in& from) override;

  protected:
    virtual void SendMsg(CMsg* msg) override;
  };
}

#endif