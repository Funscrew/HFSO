#include "CSimHFSOEndpoint.h"

using namespace HFSO::Tests;


// ----------------------------------------------------------------------------------------------------------------
CSimHFSOEndpoint::CSimHFSOEndpoint(CPlayer& data_, CHFSOClient* parent_, IUdpBlaster* udp_)
  : CHFSOEndpoint(data_, parent_, udp_)
{
  memset(&LastSentMessage, 0, sizeof(CMsg));
  memset(&LastReceivedMessage, 0, sizeof(CMsg));

  int x = 10;
}

// ----------------------------------------------------------------------------------------------------------------
void CSimHFSOEndpoint::OnMessage(const CMsg* msg, size_t msgSize, const sockaddr_in& from)
{
  CHFSOEndpoint::OnMessage(msg, msgSize, from);
  LastReceivedMessage = *msg;
  if (LastReceivedMessage.Header.Type == 3)
  {
    int x = 10;
  }
  // This is where we will log something.....
  // throw std::runtime_error("complete me!");
}

// ----------------------------------------------------------------------------------------------------------------
void CSimHFSOEndpoint::SendMsg(CMsg* msg)
{
  // This is where we will log something.....
  LastSentMessage = *msg;
  CHFSOEndpoint::SendMsg(msg);
  
  // throw std::runtime_error("complete me!");
}

