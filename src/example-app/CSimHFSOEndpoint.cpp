#include "CSimHFSOEndpoint.h"

using namespace HFSO::Tests;


// ----------------------------------------------------------------------------------------------------------------
void CSimHFSOEndpoint::OnMessage(const CMsg* msg, size_t msgSize, const sockaddr_in& from)
{
  throw std::runtime_error("complete me!");
}

// ----------------------------------------------------------------------------------------------------------------
void CSimHFSOEndpoint::SendMsg(CMsg* msg)
{
  throw std::runtime_error("complete me!");
}

