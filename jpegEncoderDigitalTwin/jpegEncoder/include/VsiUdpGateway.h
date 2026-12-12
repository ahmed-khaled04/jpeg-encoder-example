//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2025 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiUdpGateway_h
#define _VsiUdpGateway_h

#include "VsiCommon.h"
#include "VsiEthTransportAdapter.h"

#include <pthread.h>
#include <iostream>
#include <map>
#include <set>
#include <string.h>
#include <time.h>
#include <vector>
#include <unistd.h>
#include <queue>
#include <algorithm>

#include "XlEtherPacketSnooper.h"

#define UDP_BIND_FIRST_PACKET_TIMEOUT_IN_NS  3000
#define MAX_UDP_PAYLOAD_SIZE    			 1472

static unsigned char  defaultMacAddress[] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff};
static unsigned char  defaultIpAddress[]  = {0x00, 0x00, 0x00, 0x00};
static unsigned short defaultPortNumber   = 0;

struct UdpPort
{
    unsigned short myPortNumber   = 0;
    unsigned short destPortNumber = 0;
    bool receivedFirstPacket      = false;
    bool isServerPort             = false;
    unsigned char destMacAddress[ETH_ADDR_NUM_BYTES];
    unsigned char destIpAddress[IPV4_ADDR_NUM_BYTES];
    std::vector <unsigned char> receiveBuffer;
};

typedef void (*VsiUdpGatewayTxCallbackType) (unsigned int portIndex,
                                             void *context);
typedef void (*VsiUdpGatewayRxCallbackType) (unsigned char *payload,
                                             unsigned numBytes,
                                             unsigned short destPortNumber,
                                             unsigned short srcPortNumber,
                                             void *context);

using namespace XlEtherPacketSnooper;

class VsiUdpGateway
{
  private:
    // My own MAC and IP addresses and socket port
    unsigned char myMacAddress[ETH_ADDR_NUM_BYTES];
    unsigned char myIpAddress[IPV4_ADDR_NUM_BYTES];
    
    std::vector <UdpPort> udpPorts;
    
    EtherPacket* receivedEtherIpv4Packet;
    Ipv4Packet*  receivedIpv4Packet;
    UdpPacket*   receivedUdpPacket;

    EtherFrame*  etherFrame;
    EtherPacket* etherPacket;
    Ipv4Packet*  ipv4Packet;
    UdpPacket*   udpPacket;

    std::queue <RxFrameStruct> receivedEtherPacketQueue;

    VsiUdpGatewayRxCallbackType dRecvEthernetPacket;
    void *dRecvEthernetPacketContext;

    VsiUdpGatewayTxCallbackType dSendEthernetPacket;
    void *dSendEthernetPacketContext;

    bool isGatewayTerminated;
    VsiEthTransportAdapter* dTransportAdapter;

    uint16_t randomPortNumber;

  public:
    VsiUdpGateway(VsiEthTransportAdapter* transportAdapter,
    unsigned char myMacAddress[],
    unsigned char myIpAddress[]);
    ~VsiUdpGateway();

    //---------------------------------------------------------
    // Methods used in establishing and closing connections
    //---------------------------------------------------------
    uint16_t udpConnect(unsigned char destIpAddress[IPV4_ADDR_NUM_BYTES],
                        unsigned short destPortNumber,
                        unsigned short myPortNumber = 0, 
                        EtherPacket * receivedEtherIpv4Packet = NULL);
    uint16_t udpBind(unsigned short serverPortNumber, EtherPacket * receivedEtherIpv4Packet);
    void terminate();
    bool isTerminated();

    //---------------------------------------------------------
    // Main packet send/receive functions
    //---------------------------------------------------------
    void sendEthernetPacket(unsigned short portNumber,
                            unsigned char *payload,
                            unsigned numBytes,
                            bool isLastDataSegment = true);

    //---------------------------------------------------------
    // Methods used by VsiIpGateway
    //---------------------------------------------------------
    void addUdpPort(uint16_t myPortNumber, 
                    uint16_t destPortNumber, 
                    unsigned char* destIpAddress, 
                    unsigned char* destMacAddress = defaultMacAddress, 
                    bool isServerPort = false);
	void setPortDestMacAddress(unsigned char* destMacAddress, uint16_t portNumber);
    void constructInitialUdpPacket(Ipv4Packet *ipv4Packet, 
                                   EtherPacket * receivedEtherIpv4Packet, 
                                   EtherFrame * etherFrame, 
                                   EtherPacket * etherPacket);
    void destroyInvalidConnection(unsigned short myPortNumber);
    
	void processReceivedPacket(EtherPacket * receivedEtherPacket, 
                               unsigned int receivedEtherPacketNumBytes);
    
    //---------------------------------------------------------
    // Methods used to register callbacks
    //---------------------------------------------------------
    void registerTxCallback(void *context, VsiUdpGatewayTxCallbackType callback)
    {
        dSendEthernetPacketContext = context;
        dSendEthernetPacket = callback;
    }
    void registerRxCallback(void *context, VsiUdpGatewayRxCallbackType callback)
    {
        dRecvEthernetPacketContext = context;
        dRecvEthernetPacket = callback;
    }

  private:
    //---------------------------------------------------------
    // Helper functions
    //--------------------------------------------------------- 
    void constructUdpPacket(EtherPacket* receivedEther,
                            unsigned int portIndex,
                            unsigned numBytes = 0,
                            unsigned char * payload = NULL);
    void sendUdpPacket(EtherPacket* receivedEther,
                        unsigned int portIndex,
                        unsigned numBytes = 0,
                        unsigned char * payload = NULL,
                        bool isLastDataSegment = true);
    int getPortIndex(unsigned short portNumber);
    int getPortIndexUsingDestPortNumber(unsigned short portNumber);
    unsigned short calculateUdpHeaderChecksum(EtherPacket * packet);
    bool isCorrectUdpChecksum(EtherPacket * packet);
};
#endif
