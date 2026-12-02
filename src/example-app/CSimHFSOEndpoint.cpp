#include "CSimHFSOEndpoint.h"

using namespace HFSO::Tests;

constexpr int UNLIMITED = -1;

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
const CMsgHistory* CSimHFSOEndpoint::GetSentMessage(EMsgType type)
{
  return GetSentMessage(type, -1);
}
// ----------------------------------------------------------------------------------------------------------------
const CMsgHistory* CSimHFSOEndpoint::GetSentMessage(EMsgType type, int afterTime)
{
  auto res = FindInHistory(SentMessages, type, afterTime);
  return res;
}


// ----------------------------------------------------------------------------------------------------------------
const CMsgHistory* CSimHFSOEndpoint::GetReceivedMessage(EMsgType type)
{
  return GetReceivedMessage(type, -1);
}

// ----------------------------------------------------------------------------------------------------------------
const CMsgHistory* CSimHFSOEndpoint::GetReceivedMessage(EMsgType type, int afterTime)
{
  auto res = FindInHistory(ReceivedMessages, type, afterTime);
  return res;
}

// ----------------------------------------------------------------------------------------------------------------
const CMsgHistory* CSimHFSOEndpoint::FindInHistory(EZQ<CMsgHistory, QUEUE_SIZE>& queue, EMsgType type, int afterTime)
{
  size_t size = queue.Count();
  for (size_t i = 0; i < size; i++)
  {
    CMsgHistory& e = queue.Peek(i);
    if (e.Msg.Header.Type == (uint8_t)type) {
      if (afterTime != -1) {
        if (e.Time <= afterTime) { continue; }
      }
      return &e;
    }
  }

  return nullptr;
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
    if (count == UNLIMITED) {
      cancel = true;
    }
    else {
      cancel = count > 0;
      count--;
      if (count <= 0) {
        _ToCancel.erase(msgType);
      }
      else {
        _ToCancel[msgType] = count;
      }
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

