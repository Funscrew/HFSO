#include "CSimHFSOEndpoint.h"

using namespace HFSO::Tests;


// ----------------------------------------------------------------------------------------------------------------
CSimHFSOEndpoint::CSimHFSOEndpoint(CPlayer& data_, CHFSOClient* parent_, IUdpBlaster* udp_)
  : CHFSOEndpoint(data_, parent_, udp_)
{
  memset(&LastSentMessage, 0, sizeof(CMsg));
  memset(&LastReceivedMessage, 0, sizeof(CMsg));
  memset(&LastCancelledMessage, 0, sizeof(CMsg));

  int x = 10;
}

// ----------------------------------------------------------------------------------------------------------------
void CSimHFSOEndpoint::SetReceiveMsgCancel(EMsgType type, int nTimes)
{
  auto it = _ToCancel.find(type);
  if (it == _ToCancel.end()) {
    _ToCancel[type] = nTimes;
  }
  else {
    // TODO: Maybe warn that we already have a cancel setup?
    _ToCancel[type] = nTimes;
  }
}

// ----------------------------------------------------------------------------------------------------------------
void CSimHFSOEndpoint::OnMessage(const CMsg* msg, size_t msgSize, const sockaddr_in& from)
{
  // Check for message cancel:
  bool cancel = false;
  auto msgType = (EMsgType)msg->Header.Type;
  auto it = _ToCancel.find((EMsgType)msg->Header.Type);
  if (it != _ToCancel.end())
  {
    int count = _ToCancel[msgType];
    cancel = count > 0;
    count--;
    if (count <= 0) {
      _ToCancel.erase(msgType);
    }
    else {
      _ToCancel[msgType] = count;
    }
  }

  if (!cancel) {
    CHFSOEndpoint::OnMessage(msg, msgSize, from);
    LastReceivedMessage = *msg;
  }
  else { 
    // TODO: Log this for debugging purposes.
    LastCancelledMessage = *msg;
  }

}

// ----------------------------------------------------------------------------------------------------------------
void CSimHFSOEndpoint::SendMsg(CMsg* msg)
{
  // This is where we will log something.....
  LastSentMessage = *msg;
  CHFSOEndpoint::SendMsg(msg);

  // throw std::runtime_error("complete me!");
}

