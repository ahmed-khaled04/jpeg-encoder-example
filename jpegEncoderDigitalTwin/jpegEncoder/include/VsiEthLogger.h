//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiEthLogger_h
#define _VsiEthLogger_h

#include "VsiProtocolLogger.h"
#include "XlEtherPacketSnooper.h"
#include "VsiDatabase.h"

using namespace XlEtherPacketSnooper;
using XlEtherPacketSnooper::EtherPacket;

class VsiEthLogger : public VsiProtocolLogger {
public:
    VsiEthLogger();
    virtual ~VsiEthLogger();
    
    // Implement schema generation for Ethernet
    void generateSchema() override;
    
    // Log Ethernet packet
    void logPacket(const EtherPacket *packet, unsigned packetTotalNumBytes, uint64_t currentTimeInNs);
    
private:
    // Helper functions
    std::string writeEthernetEventSchema(const char* eventName);
    bool isAckEvent(const EtherPacket* packet);
    std::string macArrayToString(const unsigned char* macAddress);
    bool isMulticastMacAddress(const unsigned char macAddress[ETH_ADDR_NUM_BYTES]);
    
    // Constants for Ethernet packet parsing
    static constexpr int ETH_IPV4_HEADER_LEN = 20;
    static constexpr int ETH_IPV4_TCP_HEADER_LEN = 20;
    static constexpr int ETH_IPV4_UDP_HEADER_LEN = 8;
};

#endif // _VsiEthLogger_h
