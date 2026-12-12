//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2026 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiIgmpGateway_h
#define _VsiIgmpGateway_h

#include <pthread.h>
#include <iostream>
#include <string.h>
#include <vector>
#include <unistd.h>
#include <algorithm>

#include "XlEtherPacketSnooper.h"

#define MSG_VSI_IGMP_GATEWAY "VSI-IGMP-GATEWAY"
typedef void (*VsiIgmpGatewayTxCallbackType) (unsigned int portIndex, void *context);

using namespace XlEtherPacketSnooper;

class VsiIgmpGateway
{
  private:
    
    EtherPacket* receivedEtherIpv4Packet;
    Ipv4Packet*  receivedIpv4Packet;
    IgmpPacket*  receivedIgmpPacket;

    EtherFrame*  etherFrame;
    EtherPacket* etherPacket;
    Ipv4Packet*  ipv4Packet;
    IgmpPacket*  igmpPacket;
    unsigned char myMacAddress[ETH_ADDR_NUM_BYTES];
    unsigned char myIpAddress[IPV4_ADDR_NUM_BYTES];

    VsiIgmpGatewayTxCallbackType dSendEthernetPacket;
    void *dSendEthernetPacketContext;

  public:

    VsiIgmpGateway();
    ~VsiIgmpGateway();

    //---------------------------------------------------------
    // Methods used by VsiIpGateway
    //---------------------------------------------------------
    void constructInitialIgmpPacket(Ipv4Packet *ipv4Packet, 
                                   EtherPacket * receivedEtherIpv4Packet, 
                                   EtherFrame * etherFrame, 
                                   EtherPacket * etherPacket,
                                   unsigned char macAddress[ETH_ADDR_NUM_BYTES],
                                   unsigned char ipAddress[IPV4_ADDR_NUM_BYTES]);
    void sendImmediateReplyPacket();
	  void processReceivedPacket(EtherPacket * receivedEtherPacket, 
                               unsigned int receivedEtherPacketNumBytes);

    bool hasPendingResponse();
    bool isMemberOfMulticastGroup(unsigned char multicastIp[IPV4_ADDR_NUM_BYTES]);
    
    void joinMulticastGroup(unsigned char multicastIp[IPV4_ADDR_NUM_BYTES]);
    void leaveMulticastGroup(unsigned char multicastIp[IPV4_ADDR_NUM_BYTES]);
    
    //---------------------------------------------------------
    // Methods used to register callbacks
    //---------------------------------------------------------
    void registerTxCallback(void *context, VsiIgmpGatewayTxCallbackType callback)
    {
        dSendEthernetPacketContext = context;
        dSendEthernetPacket = callback;
    }

  private:
    std::vector <std::string> multicastGroupMemberships;
    unsigned char queriedGroup[IPV4_ADDR_NUM_BYTES];
    bool isGeneralQuery;
    bool isPendingMembershipReport;

    //---------------------------------------------------------
    // Helper Functions
    //---------------------------------------------------------
    void constructIgmpPacket(IgmpPacket::IgmpType igmpType, unsigned char multicastGroupIp[IPV4_ADDR_NUM_BYTES]);
    void sendMulticastMembershipReport();
    bool parseIpStringToBytes(const std::string &ipString, unsigned char ipBytes[IPV4_ADDR_NUM_BYTES]);
    bool isCorrectIgmpChecksum(EtherPacket * packet);
    unsigned short calculateIgmpHeaderChecksum(IgmpPacket * igmpPacket, unsigned len);
};
#endif
