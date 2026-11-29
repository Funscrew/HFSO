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
CMsgHistory& CSimHFSOEndpoint::GetSentMessage(EMsgType type)
{
  CMsgHistory& res = FindInHistory(SentMessages, type, -1);
  return res;
}

// ----------------------------------------------------------------------------------------------------------------
CMsgHistory& CSimHFSOEndpoint::GetReceivedMessage(EMsgType type)
{
  CMsgHistory& res = FindInHistory(ReceivedMessages, type, -1);
  return res;
}

// ----------------------------------------------------------------------------------------------------------------
CMsgHistory& CSimHFSOEndpoint::FindInHistory(EZQ<CMsgHistory, QUEUE_SIZE>& queue, EMsgType type, int afterTime)
{
  size_t size = queue.Count();
  for (size_t i = 0; i < size; i++)
  {
    CMsgHistory& e = queue.Peek(i);
    if (e.Msg.Header.Type == (uint8_t)type) {
      return e;
    }
  }

  throw std::runtime_error("Could not find a message with that type!");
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
    LastReceivedMessage = *msg;
    AddMessageToHistory(ReceivedMessages, LastReceivedMessage);

    CHFSOEndpoint::OnMessage(msg, msgSize, from);
  }
  else {
    // TODO: Log this for debugging purposes.
    LastCancelledMessage = *msg;
    AddMessageToHistory(CancelledMessages, LastCancelledMessage);
  }

}

// ----------------------------------------------------------------------------------------------------------------
void CSimHFSOEndpoint::SendMsg(CMsg* msg)
{
  // This is where we will log something.....
  LastSentMessage = *msg;
  AddMessageToHistory(SentMessages, LastSentMessage);

  CHFSOEndpoint::SendMsg(msg);
}

// ----------------------------------------------------------------------------------------------------------------
void CSimHFSOEndpoint::AddMessageToHistory(EZQ<CMsgHistory, QUEUE_SIZE>& queue, CMsg& msg)
{
  int now = Now();
  int threshold = now - MAX_QUEUE_TIME;

  while (queue.Count() > 0) {
    auto f = queue.First();
    if (f.Time <= threshold) {
      queue.Pop();
    }
    else {
      break;
    }
  }

  CMsgHistory m;
  m.Msg = msg;
  m.Time = now;
  queue.Push(m);
}

