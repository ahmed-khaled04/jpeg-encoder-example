//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiTcpGateway_h
#define _VsiTcpGateway_h

#include "VsiCommon.h"

#include <pthread.h>
#include <iostream>
#include <map>
#include <string.h>
#include <time.h>
#include <vector>
#include <unistd.h>
#include <queue>
#include <algorithm>

#include "XlEtherPacketSnooper.h"
#include "VsiTcpPort.h"

#include "VsiEthTransportAdapter.h"

#define TCP_NUM_ATTEMPTS                    100
#define WAIT_STEP_IN_NS                     10
#define MAX_WAIT_STEP                       100000
#define TCP_CONNECT_TIMEOUT_IN_NS           3000
#define MAX_TCP_CONNECT_TIMEOUT             300000000
#define TCP_LISTEN_TIMEOUT_IN_NS            100000
#define MAX_TCP_LISTEN_TIMEOUT              300000000
#define TCP_LISTEN_ACK_TIMEOUT_IN_NS        3000
#define MAX_TCP_LISTEN_ACK_TIMEOUT_IN_NS    500000000
#define MAX_TCP_PAYLOAD_SIZE    			1460

struct RxFrameStruct
{
    unsigned char rxEthFrame[XlEtherPacketSnooper::ETH_PACKET_MAX_BYTES];
};

enum TcpPacketType 
{
  SYN_PACKET        = 0,
  SYN_ACK_PACKET    = 1,
  ACK_PACKET        = 2,
  PSH_ACK_PACKET    = 3,
  DATA_ACK_PACKET   = 4,
  FIN_ACK_PACKET    = 5,
};

typedef void (*VsiTcpGatewayTxCallbackType) (unsigned int portIndex,
                                             void *context);
typedef void (*VsiTcpGatewayRxCallbackType) (unsigned char *payload,
                                             unsigned numBytes,
                                             unsigned short destPortNumber,
                                             unsigned short srcPortNumber,
                                             void *context);

using namespace XlEtherPacketSnooper;

class VsiTcpGateway
{
  private:

    // My own MAC and IP addresses and socket port
    unsigned char myMacAddress[ETH_ADDR_NUM_BYTES];
    unsigned char myIpAddress[IPV4_ADDR_NUM_BYTES];

    // Destination MAC and IP addresses and socket port
    unsigned char destMacAddress[ETH_ADDR_NUM_BYTES];
    unsigned char destIpAddress[IPV4_ADDR_NUM_BYTES];
    
	std::vector<VsiTcpPort*> tcpPorts;
	std::map <unsigned short, unsigned int> tcpPortIndex;
    
    EtherPacket* receivedEtherIpv4Packet;
    Ipv4Packet*  receivedIpv4Packet;
    TcpPacket*   receivedTcpPacket;

    EtherFrame*  etherFrame;
    EtherPacket* etherPacket;
    Ipv4Packet*  ipv4Packet;
    TcpPacket*   tcpPacket;

    bool startedTerminationProcess;
    bool isGatewayTerminated;

    std::queue <RxFrameStruct> receivedEtherPacketQueue;
    std::queue <RxFrameStruct> receivedFinPacketQueue;

    VsiTcpGatewayRxCallbackType dRecvEthernetPacket;
    void *dRecvEthernetPacketContext;

    VsiTcpGatewayTxCallbackType dSendEthernetPacket;
    void *dSendEthernetPacketContext;

    VsiEthTransportAdapter* dTransportAdapter;

  public:
    VsiTcpGateway(VsiEthTransportAdapter* transportAdapter,
    unsigned char myMacAddress[],
    unsigned char myIpAddress[]);
    ~VsiTcpGateway();

    //---------------------------------------------------------
    // Methods used in establishing and closing connections
    //---------------------------------------------------------
    uint16_t tcpConnect(unsigned char destIpAddress[IPV4_ADDR_NUM_BYTES],
                        unsigned short destPortNumber,
                        unsigned short myPortNumber = 0, 
                        EtherPacket * receivedEtherIpv4Packet = NULL);
    uint16_t tcpListen(unsigned short serverPortNumber, EtherPacket * receivedEtherIpv4Packet);
    uint16_t tcpClose(unsigned short myPortNumber, EtherPacket * receivedEtherIpv4Packet);
    void terminate(EtherPacket * receivedEtherIpv4Packet);
    bool isTerminationOnGoing();
    bool isTerminated();

    //---------------------------------------------------------
    // Main packet send/receive functions
    //---------------------------------------------------------
    void sendEthernetPacket(unsigned short destPortNumber,
                            unsigned char *payload,
                            unsigned numBytes,
                            bool isLastDataSegment = true);

    //---------------------------------------------------------
    // Methods used by VsiIpGateway
    //---------------------------------------------------------
    bool isRstFlagSet(uint16_t portNumber);
    void resetRstFlag(uint16_t portNumber);
    bool getIsGatewayTerminated();
    void addTcpPort(uint16_t myPortNumber, unsigned char* destIpAddress, 
					   uint16_t destPortNumber);
	void setPortDestMacAddress(unsigned char* destMacAddress, uint16_t portNumber);
    void constructInitialTcpPacket(Ipv4Packet *ipv4Packet, 
                                   EtherPacket * receivedEtherIpv4Packet, 
                                   EtherFrame * etherFrame, 
                                   EtherPacket * etherPacket);
    void destroyInvalidConnection(unsigned short myPortNumber);
	void processReceivedPacket(EtherPacket * receivedEtherPacket, 
                               unsigned int receivedEtherPacketNumBytes);
    void sendImmediateReplyPacket();
    
    //---------------------------------------------------------
    // Methods used to register callbacks
    //---------------------------------------------------------
    void registerTxCallback(void *context, VsiTcpGatewayTxCallbackType callback)
    {
        dSendEthernetPacketContext = context;
        dSendEthernetPacket = callback;
    }
    void registerRxCallback(void *context, VsiTcpGatewayRxCallbackType callback)
    {
        dRecvEthernetPacketContext = context;
        dRecvEthernetPacket = callback;
    }

  private:
    //---------------------------------------------------------
    // Helper functions
    //--------------------------------------------------------- 
    void constructTcpPacket(TcpPacketType tcpPacketType,
                            EtherPacket* receivedEther,
                            unsigned int portIndex,
                            unsigned numBytes = 0,
                            unsigned short destPortNumber = 0,
                            unsigned char * payload = NULL);
    void sendTcpPacket(TcpPacketType tcpPacketType,
                        EtherPacket* receivedEther,
                        unsigned int portIndex,
                        unsigned numBytes = 0,
                        unsigned short destPortNumber = 0,
                        unsigned char * payload = NULL,
                        bool isLastDataSegment = true);
    void isExpectedAckPacketReceived(unsigned int portIndex);
    int getPortIndex(unsigned short portNumber);
    unsigned int getPortIndexUsingDestPortNumber(unsigned short portNumber);
    bool isAllConnectionsEstablished();
    bool isCorrectTcpChecksum(EtherPacket * packet, unsigned int portIndex);
    void advanceTcpClosePropagationDelay();
};
#endif
