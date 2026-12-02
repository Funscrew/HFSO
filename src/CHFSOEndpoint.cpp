#include "CHFSOEndpoint.h"
#include "CHFSOClient.h"
#include "CMsg.h"
#include "drewCo.Logging.hpp"

using namespace drewCo::Logging;

#ifndef ARRAY_SIZE
#  define ARRAY_SIZE(a)    (sizeof(a) / sizeof((a)[0]))
#endif

namespace funscrew::HFSO {

  typedef bool (CHFSOEndpoint::* DispatchFn)(const CMsg* msg, int msgSize);

  // NOTE:  A table of function pointers is used so that the values from EMsgType
  // can be used to index into this.
  static const DispatchFn msgHandlers[] = {
     &CHFSOEndpoint::OnInvalid,
     &CHFSOEndpoint::OnSyncRequest,
     &CHFSOEndpoint::OnSyncReply,
     &CHFSOEndpoint::OnDisconnect,
     &CHFSOEndpoint::OnDisconnectAck,

     //&CHFSOEndpoint::OnInput,            
     //&CHFSOEndpoint::OnQualityReport,    
     //&CHFSOEndpoint::OnQualityReply,     
     //&CHFSOEndpoint::OnKeepAlive,        
     //&CHFSOEndpoint::OnInputAck,         
     //&CHFSOEndpoint::OnData					     
  };

  // -------------------------------------------------------------------------------------------------------------
  bool CHFSOEndpoint::OnInvalid(const CMsg* msg, int msgSize)
  {
    throw std::runtime_error("Invalid message received!");
  }
  // -------------------------------------------------------------------------------------------------------------
  bool CHFSOEndpoint::OnSyncRequest(const CMsg* msg, int msgSize)
  {
    if (_State != EEndpointState::Connecting) {
      // throw std::runtime_error("Invalid state for sending sync requests!");
      // TODO: LOG:
      return false;
    }

    // Only respond up to a certain point...
    auto& rq = msg->Content.SyncRequest;
    if (rq.SyncNumber == _ConnectData.AckedSyncNumber + 1)
    {
      // Acceptable, send the reply!
      CMsg* reply = new CMsg(EMsgType::SyncReply);
      auto& rs = reply->Content.SyncReply;

      // Now we can decide if we are done with the sync operation....
      // This happens when there is no more metadata to exchange.
      bool metadataOK = _Parent->HandleSyncMetadata(this, msg);
      rs.Ready = 0;
      rs.SyncNumberAck = metadataOK ? rq.SyncNumber : _ConnectData.AckedSyncNumber;

      _ConnectData.AckedSyncNumber = rs.SyncNumberAck;

      if (rq.DataSize == 0 && metadataOK) {
        rs.Ready = 1;
      }

      SendMsg(reply);
    }

    // TODO: LOG:
    // Log the fact that we didn't receive a sync request with the expected number!
    return true;
  }

  // -------------------------------------------------------------------------------------------------------------
  void CHFSOEndpoint::SetState(EEndpointState newState)
  {
    auto oldState = _State;
    _State = newState;

    switch (newState) {
    case EEndpointState::Connected:
    {
      auto evt = new CEndpointEvent(EEventType::ClientConnected);
      evt->Content.Connected.Endpoint = this;
      _Parent->AddEndpointEvent(evt);
    }
    break;

    case EEndpointState::Disconnecting:
    {
      if (_State != EEndpointState::Connected) {
        // TODO: Log some kind of warning! --> do we need to do this for other states ?  probably....
      }
      _ConnectData.DisconnectStart = Now();

      if (_ConnectData.IsRemoteDisconnect) {
        // Remote is disconnecting, so let's send an ACK.
        // We will also mark the endpoint as disconnected, even if the disconnect ACK never reaches them.
        SendDisconnectAck();
      }
      else {
        SendDisconnectMessage();
      }

    }
    break;

    case EEndpointState::Disconnected:
    {
      auto evt = new CEndpointEvent(EEventType::ClientDisconnected);
      evt->Content.Disconnected.Endpoint = this;
      _Parent->AddEndpointEvent(evt);
    }
    break;


    default:
      // LOG?
      // TEMP:
      // Log::Debug
      // printf("No handler for new state: %d\n", newState);
      break;
    };

    if (oldState != newState) {
      CEndpointStateChangedArgs args;
      args.OldState = oldState;
      args.NewState = _State;

      OnStateChanged.Trigger(this, args);
    }
  }

  // -------------------------------------------------------------------------------------------------------------
  bool CHFSOEndpoint::OnSyncReply(const CMsg* msg, int msgSize)
  {
    auto& rs = msg->Content.SyncReply;
    _ConnectData.AckedSyncNumber = rs.SyncNumberAck;

    if (rs.Ready) {
      SetState(EEndpointState::Connected);
    }
    else {
      SendSyncRequest();
    }
    return true;
  }

  // -------------------------------------------------------------------------------------------------------------
  bool CHFSOEndpoint::OnDisconnect(const CMsg* msg, int msgSize) {
    // Let the remote know that we are going to disconnect too.
    // NOTE: This will probably cause problems if the disconnect ACK signal isn't sent out....
    this->Disconnect(EDisconnectReason::RemoteDisconnect);
    return true;
  }

  // -------------------------------------------------------------------------------------------------------------
  bool CHFSOEndpoint::OnDisconnectAck(const CMsg* msg, int msgSize) {
    SetState(EEndpointState::Disconnected);
    return true;
  }

  // -------------------------------------------------------------------------------------------------------------
  bool CHFSOEndpoint::OnInput(const CMsg* msg, int msgSize)
  {
    throw std::runtime_error("not supported!");
  }
  // -------------------------------------------------------------------------------------------------------------
  bool CHFSOEndpoint::OnQualityReport(const CMsg* msg, int msgSize)
  {
    throw std::runtime_error("not supported!");
  }
  // -------------------------------------------------------------------------------------------------------------
  bool CHFSOEndpoint::OnQualityReply(const CMsg* msg, int msgSize)
  {
    throw std::runtime_error("not supported!");
  }
  // -------------------------------------------------------------------------------------------------------------
  bool CHFSOEndpoint::OnKeepAlive(const CMsg* msg, int msgSize)
  {
    throw std::runtime_error("not supported!");
  }


  // -------------------------------------------------------------------------------------------------------------
  CHFSOEndpoint::CHFSOEndpoint(CPlayer& data_, CHFSOClient* parent_, IUdpBlaster* udp_) {
    if (_State != EEndpointState::Available) {
      throw std::runtime_error("Can't initialize an endpoint that isn't available!");
    }
    _Parent = parent_;
    _UDP = _Parent->UDP();
    _PlayerData = data_;
    _State = EEndpointState::Disconnected;

    _RemoteAddr = CreateAddr(_PlayerData.Host, _PlayerData.Port);
  }

  // -------------------------------------------------------------------------------------------------------------
  void CHFSOEndpoint::OnMessage(const CMsg* msg, size_t msgSize, const sockaddr_in& from) {

    // Local / open endpoints don't handle messages.
    if (_PlayerData.IsLocal || _State == EEndpointState::Available) { return; }

    // Make sure that the message is for us.
    auto& _peer_addr = _RemoteAddr;
    bool isForMe = _peer_addr.sin_addr.s_addr == from.sin_addr.s_addr &&
      _peer_addr.sin_port == from.sin_port;

    if (!isForMe) { return; }

    _ConnectData.LastReceived = Now();

    // Make sure we are coming from the right place.
    // See notes on 'RemoteMagic' for more information.
    if (!msg->IsSyncMessage()) {
      if (msg->Header.Magic != _ConnectData.RemoteMagic)
      {
        // TODO: LOG:
        // bad magic!
        return;
      }
    }

    // Filter OOP.  Any packet that is received out of order is simply dropped.
    // Other endpoint will have to re-send. TEST:
    auto seq = msg->Header.Sequence;
    uint16_t skipped = seq - _RecvSequence;
    if (skipped > 0x8000)
    {
      // TODO: LOG:  This is def. something that we would want to keep stats on!
      return;
    }
    _RecvSequence = seq;

    uint8_t msgType = (uint8_t)msg->Header.Type;
    if (msgType > ARRAY_SIZE(msgHandlers))
    {
      OnInvalid(msg, msgSize);
    }
    else {
      bool handled = (this->*(msgHandlers[msgType]))(msg, msgSize);

      //// NOTE: This kind of logic makes me think more and more that the stats should be in UDPBlaster.
      //Stats.LastReceiveTime = _UDP->Clock()->GetTime();
      //Stats.BytesReceived += msgSize;

      //if (handled) {
      //  Stats.LastReceiveTime = _UDP->Clock()->GetTime();
      //  Stats.BytesReceived += msgSize;
      //}
    }

    // printf("I will handle a message!");
  }

  // -------------------------------------------------------------------------------------------------------------
  // NOTE: OnLoopPoll
  void CHFSOEndpoint::Update() {
    // Local / open endpoints don't need to update.
    if (_PlayerData.IsLocal || _State == EEndpointState::Available) { return; }

    auto now = Now();

    switch (_State) {
    case EEndpointState::Connecting:
    {
      // Continue to exchange sync packets:
      // Once we are synced we can proceed to metadata exchange...
      // TODO: Check for last send time.  If too long, then re-send the sync request.
      // Give up on connection if the total timeout period is gone.

      auto elapsed = now - _ConnectData.ConnectStart;
      if (elapsed >= _Parent->_Options.ConnectTimeout) {
        // TODO: LOG:
        // We will disconnect now....
        Disconnect(EDisconnectReason::ConnectTimeout);
      }
    }
    break;

    case EEndpointState::Connected:
    {
      // We are connected to the other client, so what to do.....
      int x = 10;

      // TODO: Check time for + resend pending outputs. (that is something that is rollback client specific!)
      // TODO: Check time for + send quality report.
      // TODO: Check time for + send keepalive messages (no reply needed)
      // TODO: Check time for + disconnect if we stopped receiving from the remote.
      int idleElapsed = now - _ConnectData.LastReceived;
      if (idleElapsed >= _Parent->_Options.IdleTimeout)
      {
        Disconnect(EDisconnectReason::IdleTimeout);
      }
      // --> In this case we will start sending out the disconnect notices each update.
      // If we don't receive them in a timely fashion, then we will force the disconnect.
      // This is how the normal disconnect logic is going to work...
    }
    break;

    case EEndpointState::Disconnecting:
    {
      auto elapsed = now - _ConnectData.DisconnectStart;
      if (elapsed >= _Parent->_Options.DisconnectTimeout) {
        Disconnect(EDisconnectReason::DisconnectTimeout);
      }
      else {
        auto sinceLast = now - _ConnectData.LastDisconnectMsg;
        if (sinceLast >= _Parent->_Options.ResendInterval)
        {
          // TODO: Let's use an array to see when a certain last message was sent....
          // Then a convenience function to measure the elapsed time since it was sent....
          if (_ConnectData.IsRemoteDisconnect) {
            SendDisconnectAck();
            _ConnectData.LastDisconnectMsg = now;
          }
          else {
            SendDisconnectMessage();
            _ConnectData.LastDisconnectMsg = now;
          }
        }
      }
    }
    break;

    case EEndpointState::Disconnected:
      // DO NOTHING:  We aren't connected!
      break;

    default:
      throw std::runtime_error("This state is not supported!");
      // case EEndpointState::Available:
    }
  }

  // -------------------------------------------------------------------------------------------------------------
  int CHFSOEndpoint::Now() const {
    // TODO: Is there a way that we can get this once and then use the same val for the current frame instead
    // of always calling the timing function over and over?  I think that would be cool!
    return _UDP->Clock()->GetTime();
  }

  // -------------------------------------------------------------------------------------------------------------
  void CHFSOEndpoint::Disconnect(EDisconnectReason reason)
  {
    // TODO: Log this event....
    _DisconnectReason = reason;

    switch (reason) {

    case EDisconnectReason::Normal:
    {
      SetState(EEndpointState::Disconnecting);
    }
    break;

    // Both of these disconnects are immediate!
    case EDisconnectReason::RemoteDisconnect:
    {
      _ConnectData.IsRemoteDisconnect = true;
      SetState(EEndpointState::Disconnecting);
    };
    break;

    case EDisconnectReason::IdleTimeout:
    case EDisconnectReason::ConnectTimeout:
    {
      SetState(EEndpointState::Disconnected);
    }
    break;

    case EDisconnectReason::DisconnectTimeout:
    {
      if (!_ConnectData.IsRemoteDisconnect) {
        Log.Warning("Unexpected disconnect timeout was encountered!");
      }
      else {
        // This is the expected behaviour for a disconnect timeout when the remote initiated the disconnect.
        _DisconnectReason = EDisconnectReason::Normal;
      }
      SetState(EEndpointState::Disconnected);
    }
    break;

    default:
      throw std::runtime_error("The disconnect reason is not supported!");
    }
  }

  // -------------------------------------------------------------------------------------------------------------
  void CHFSOEndpoint::Complete() {

    if (IsRemotePlayer() && _State != EEndpointState::Disconnected) {
      // TODO: This should probably be an assert b/c we don't want to blow up an application because
      // somebody tried to shut down the client too early!
      throw std::runtime_error("Can't complete an endpoint that isn't disconnected!");
    }
    _State = EEndpointState::Available;
    _PlayerData = {};
    _ConnectData = {};
    ClearSendQueue();
  }

  // -------------------------------------------------------------------------------------------------------------
  void CHFSOEndpoint::BeginConnect() {

    if (_State != EEndpointState::Disconnected) {
      throw std::runtime_error("Invalid state to begin connection!");
    }

    // Local players are already connected!
    if (_PlayerData.IsLocal) {
      _State = EEndpointState::Connected;
      return;
    }

    _ConnectData = {};
    _ConnectData.AckedSyncNumber = -1;
    _ConnectData.ConnectStart = _UDP->Clock()->GetTime();

    // TODO: How do we want to care about eventing and callbacks?
    // We can have an assigned single callback, or we can hook up a whole bunch....
    // Whatever it is, this is certainly one that would be passed up to the parent....
    // So maybe instead of callback we signal the parent directly?

    // TODO: Run this through SetState() so we have a way to always trigger the thunk!
    SetState(EEndpointState::Connecting);

    // Log
    // NOTE: I think that the usual update loop will take care of connecting to peers and all that jazz....
    _ConnectData.LocalMagic = _Parent->RandInt();

    // We probably need to send a packet here, and think about metadata exchange type stuff.
    SendSyncRequest();
  }


  // -------------------------------------------------------------------------------------------------------------
  void CHFSOEndpoint::SendDisconnectMessage() {
    CMsg* msg = new CMsg(EMsgType::Disconnect);

    // TODO: When we get frame sync stuff in place we can make sure that we use the right one!
    msg->Content.Disconnect.FrameNumber = 999;

    _ConnectData.LastDisconnectMsg = Now();
    SendMsg(msg);
  }

  // -------------------------------------------------------------------------------------------------------------
  void CHFSOEndpoint::SendDisconnectAck() {
    CMsg* msg = new CMsg(EMsgType::DisconnectAck);

    // TODO: When we get frame sync stuff in place we can make sure that we use the right one!
    msg->Content.Disconnect.FrameNumber = 999;
    SendMsg(msg);
  }

  // -------------------------------------------------------------------------------------------------------------
  void CHFSOEndpoint::SendSyncRequest() {
    // NOTE: There might be one more request to send with the rest of the data....
    //if (_State != EEndpointState::Connecting) {
    //  throw std::runtime_error("Invalid state for sending sync requests!");
    //}

    CMsg* msg = new CMsg(EMsgType::SyncRequest);
    auto& rq = msg->Content.SyncRequest;
    rq.SessionId = _Parent->SessionId();
    rq.PlayerIndex = _PlayerData.PlayerIndex;

    // NOTE: Custom / multipart data exchange needs to be thought about / examined.....
    // This has a lot to do with sequence numbers too.
    // Probably make some test cases for this up front!
    // Sync number will def need to be a part of it....
    // Maybe the parent isn't really resposible for that either....?
    rq.SyncNumber = _Parent->GetSyncMetadata(this, rq.SyncData, rq.DataSize, MAX_DATA_SIZE);

    SendMsg(msg);
    _ConnectData.LastConnectMsg = Now();
  }


  // -------------------------------------------------------------------------------------------------------------
  void CHFSOEndpoint::SendMsg(CMsg* msg) {

    QueueEntry e;
    e.Msg = msg;
    e.SendTime = 0;

    // TEMP:  Fill in real logic later!
    // TODO: We will use a proper session ID!
    msg->Header.Magic = 0;
    msg->Header.Sequence = _SendSequence;
    _SendSequence++;

    SendQueue.Push(e);
    _ConnectData.LastMsg = Now();

    PumpSendQueue();

  }


  // -------------------------------------------------------------------------------------------------------------
  void CHFSOEndpoint::PumpSendQueue() {

    while (!SendQueue.Empty()) {

      auto& entry = SendQueue.First();
      auto now = _UDP->Clock()->GetTime();

      // TODO: Reimplement!
      // NOTE: If latency is set, then messages may not be sent this time around.
      // Like that of '_oop_percent' (below) this is probably useful for testing scenarios
      // to simulate jitter and out of order packets.
      //if (_send_latency) {
      //  // should really come up with a gaussian distribution based on the configured
      //  // value, but this will do for now.
      //  int jitter = (_send_latency * 2 / 3) + ((rand() % _send_latency) / 3);
      //  if (Platform::GetCurrentTimeMS() < _send_queue.front().queue_time + jitter) {
      //    break;
      //  }
      //}

      // TODO: Reimplement!
      // NOTE: I think there might be a cleaner way to do this.... probably just assign send_time to some nonzero value....
      //if (_oop_percent && !_oo_packet.msg && ((rand() % 100) < _oop_percent)) {
      //  int delay = rand() % (_send_latency * 10 + 1000);
      //  Utils::LogIt(CATEGORY_TEST, "creating rogue oop (seq: %d  delay: %d)", entry.msg->header.sequence_number, delay);
      //  _oo_packet.send_time = Platform::GetCurrentTimeMS() + delay;
      //  _oo_packet.msg = entry.msg;
      //  _oo_packet.dest_addr = entry.dest_addr;
      //}

          // TODO: Check out other stats that we might like to track.
      CMsg* msg = entry.Msg;

      auto size = msg->PacketSize();
      _UDP->Send((uint8_t*)(msg), size, (struct sockaddr*)&_RemoteAddr);

      delete entry.Msg;

      SendQueue.Pop();
    }


  }

  // -------------------------------------------------------------------------------------------------------------
  void CHFSOEndpoint::ClearSendQueue() {
    SendQueue.Clear();
  }

  //_packets_sent++;
  //_last_send_time = Platform::GetCurrentTimeMS();
  //_bytes_sent += msg->PacketSize();

  //msg->header.magic = _magic_number;
  //msg->header.sequence_number = _next_send_seq++;

  //_send_queue.push(QueueEntry(Platform::GetCurrentTimeMS(), _peer_addr, msg));

  //Utils::LogMsg(EMsgDirection::Send, msg);
  //PumpSendQueue();


}