//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiTcpPort_h
#define _VsiTcpPort_h

#include <mutex>
#include <vector>
#include "string.h"
#include "stdint.h"
#include "XlEtherPacketSnooper.h"

using namespace XlEtherPacketSnooper;

#define MAC_ADDRESS_STRING_SIZE 18
#define IP_ADDRESS_STRING_SIZE  16

enum tcpFlags 
{
  FIN = 0,
  SYN = 1,
  RST = 2,
  PSH = 3,
  ACK = 4,
  URG = 5
};

class VsiTcpPort

{
  private:
    // ACK state is shared by the blocking sender thread and the receive callback.
    std::mutex ackMutex;

    unsigned sendNextSequenceNumber;
    unsigned ackNumber;
    unsigned expectedAckNumber;
    unsigned expectedSeqNumber;
    bool expectedAckNumberUpdated;

    bool receivedSynAck;
    bool receivedSyn;
    bool receivedAck;
    bool receivedFin;
    bool receivedFinAck;
    bool receivedPshAck;
    bool receivedRst;

    unsigned getSendNextSequenceNumber();
    void calculateAcknowledgmentNumber(
                      TcpPacket* destPacket, unsigned short tcpSegmentLength);

  public:

    std::vector <unsigned char> receiveBuffer;
    bool isExpectedAckNumber;
    bool isThreewayHandshakeAck;
    bool finishedTerminationProcess;
    bool startedTerminationProcess;
    bool finishedThreeWayHandshake;
    bool isConnectionEstablished;
    
    unsigned short destPortNumber;
    unsigned short myPortNumber;
    unsigned char srcIpAddr[IPV4_ADDR_NUM_BYTES];
    unsigned char destIpAddr[IPV4_ADDR_NUM_BYTES];
    unsigned char destMacAddr[ETH_ADDR_NUM_BYTES];
    unsigned char srcMacAddr[ETH_ADDR_NUM_BYTES];
    
    VsiTcpPort(unsigned short portNumber);
    ~VsiTcpPort();

    void constructSynPacket(
                      TcpPacket * tcpPacket, unsigned short destPortNumber);
    void constructAckPacket(TcpPacket * tcpPacket, TcpPacket* destPacket);
    void constructDataAckPacket(TcpPacket * tcpPacket,
                                TcpPacket* destPacket,
                                unsigned short tcpSegmentLength);
    void constructSynAckPacket(TcpPacket * tcpPacket, TcpPacket* destPacket);
    void constructFinAckPacket(TcpPacket * tcpPacket);
    void constructPshAckPacket(TcpPacket * tcpPacket,
                              unsigned short destPortNumber,
                              unsigned char *payload = new unsigned char [1],
                              unsigned numBytes = 0,
                              unsigned short tcpSegmentLength = 20);
    bool isSynAckPacket(TcpPacket * tcpPacket);
    bool isFinAckPacket(TcpPacket * tcpPacket);
    bool isSynPacket(TcpPacket * tcpPacket);
    bool isAckPacket(TcpPacket * tcpPacket);
    bool isRstAckPacket(TcpPacket * tcpPacket);
    bool isPshAckPacket(TcpPacket * tcpPacket, unsigned short tcpSegmentLength);
    void setSynAckFlag();
    void setFinAckFlag();
    void setSynFlag();
    void setAckFlag();
    void setPshAckFlag();
    void setRstFlag();
    void resetSynAckFlag();
    void resetFinAckFlag();
    void resetSynFlag();
    void resetAckFlag();
    void resetPshAckFlag();
    void resetRstFlag();
    bool isSynAckFlagSet();
    bool isFinAckFlagSet();
    bool isSynFlagSet();
    bool isAckFlagSet();
    bool isPshAckFlagSet();
    bool isRstFlagSet();
    bool isExpectedAckNumberReceived();
    void resetExpectedAckNumber();
    unsigned short getTcpHeaderLength(TcpPacket* tcpPacket);
    unsigned short getTcpDataLength(
                      TcpPacket* tcpPacket,unsigned short tcpSegmentLength);
    unsigned short calculateTcpHeaderChecksum(
                      EtherPacket * etherPacket, unsigned short dataLength = 0);
};
#endif // _VsiTcpPort_h
