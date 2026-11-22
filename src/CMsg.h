#pragma once
#ifndef CMSG_H
#define CMSG_H

#pragma pack(push, 1)

constexpr uint32_t NON_RELIABLE = 0;
constexpr uint16_t MAX_DATA_SIZE = 4000;

namespace funscrew::HFSO {


  // ====================================================================================================================
  enum class EMsgType : uint8_t {
    Invalid = 0,
    SyncRequest = 1,
    SyncReply = 2,
    Disconnect = 3,
    DisconnectAck = 4,
    //Input = 3,
    //QualityReport = 4,
    //QualityReply = 5,
    //KeepAlive = 6,
    //InputAck = 7,
    //Datagram = 8,
    //Heartbeat = 9
  };

  // ====================================================================================================================
  struct CSyncMetadata {
    uint16_t Code;
    uint16_t DataSize;
    uint16_t SyncData;
  };

  // ====================================================================================================================
  struct CMsg {

    struct {
      // Magic + Sequence numbers are set during the send operation(s)
      uint16_t Magic;
      uint16_t Sequence;

      // Corresonds to EMsgType
      uint8_t Type;
    } Header;

    union {
      struct {
        uint64_t SessionId;

        /// <summary>
        /// Sequence number specific to sync operations.  All sync numbers must be acked for the connection
        /// to succeed.
        /// </summary>
        int SyncNumber;

        /// <summary>
        /// The index of the player that is making the request.  Used for parity!
        /// </summary>
        uint8_t PlayerIndex;

        uint16_t DataSize;
        // Byte array of metadata that you might want to exchange.
        // Format of the data is [TOTAL SIZE] [[CODE - 2B] [SIZE - 2B] [DATA - <SIZE>B]]...
        // DataSize == 0 means there is no more metadata!
        uint8_t SyncData[MAX_DATA_SIZE];
      } SyncRequest;

      struct {
        /// <summary>
        /// The last sequence number that we acknowledged.  This is used to ensure that metadata exchange is complete.
        /// Remote will not send new sync requests with differnt numbers before receiving this!
        /// </summary>
        uint16_t SyncNumberAck;

        /// <summary>
        /// Flag to indicate that we are ready and no more sync requests need to be sent!
        /// I don't know if we really need this or not.....
        /// </summary>
        /// REFACTOR: I don't think this is actually useful.....
        uint8_t Ready;
      } SyncReply;

      /// <summary>
      /// This is used for both Disconnect and DisconnectAck messages.
      /// </summary>
      struct {
        /// <summary>
        /// The frame number that the disconnect request was sent on / ACKed
        /// </summary>
        uint32_t FrameNumber;
      } Disconnect;

    } Content;

    // ------------------------------------------------------------------------------------------------------------
    CMsg() {}

    // ------------------------------------------------------------------------------------------------------------
    CMsg(EMsgType type) {
      Header.Type = (uint8_t)type;
    }

    // ------------------------------------------------------------------------------------------------------------
    size_t PacketSize() {
      size_t res = sizeof(Header) + DataSize();
      return res;
    }

    // ------------------------------------------------------------------------------------------------------------
    uint16_t DataSize() {
      switch (Header.Type) {
      case (uint8_t)EMsgType::SyncRequest:
      {
        uint16_t res = sizeof(uint64_t) + sizeof(int) + sizeof(uint8_t) + sizeof(uint16_t) + Content.SyncRequest.DataSize;
        return res;
      }
      case (uint8_t)EMsgType::SyncReply:
      {
        uint16_t res = sizeof(CMsg::Content.SyncReply);
        return res;
      }

      case (uint8_t)EMsgType::Disconnect:
      case (uint8_t)EMsgType::DisconnectAck:
      {
        uint16_t res = sizeof(CMsg::Content.Disconnect);
        return res;
      }

      default:
        throw std::runtime_error("Unknown / unsupported header type!");
      }
    }

    // ------------------------------------------------------------------------------------------------------------
    inline bool IsSyncMessage() const { return Header.Type == (uint8_t)EMsgType::SyncRequest || Header.Type == (uint8_t)EMsgType::SyncReply; }
  };

}

#pragma pack(pop)

#endif