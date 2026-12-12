//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiEthMonitor_h
#define _VsiEthMonitor_h

#include "VsiMonitor.h"
#include "XlEtherPacketSnooper.h"
#include "stdint.h"
#include "VsiEthLogger.h"

using namespace XlEtherPacketSnooper;
using XlEtherPacketSnooper::EtherPacket;
using XlVip::PayloadPrinter;

#define ETH_IPV4_HEADER_LEN        20
#define ETH_IPV4_TCP_HEADER_LEN    20
#define ETH_IPV4_UDP_HEADER_LEN    8
#define ETH_IPV4_IGMP_HEADER_LEN    8
#define ETH_IGMP_QUERIER_MAC_ADDRESS "00:00:00:00:00:01"

//_____________________                                        _______________
// class VsiEthMonitor \______________________________________/ markma 10Aug22
//
// This is a GMII ethernet protocol-specific SystemC TLM-2.0 subscriber to a
// canonical monitor conduit analysis component. It knows how to interpret the
// generic payload-style monitor record transaction specifically from
// monitored data packed by a PacketMonitor HDL-side transactor or
// SV-UVM driver.
//
// It extracts the Ethernet payload from the captured transaction that's fed
// into the analysis component, and updates the VSI database signal values and 
// time stamps accordingly to be printed out using specific commands from 
// the VSI Simulation control.
//----------------------------------------------------------------------------

struct connectionSignalIndex
{
  // Represents the turn of the signal that should be updated next in
  // the VSI backplane database.
  unsigned _nextIterator = 0; 
  
  // Represents the address offset at which the signal value should be
  // updated from the next received packet.
  unsigned _nextOffset = 0;
};

class VsiEthMonitor: public VsiMonitor
{
  private:
    // Represents the Offset and Iterator of each connection independently 
    // This is to accomodate for something similar to the following example: 
    // Ethernet monitor has a single offset and iterator for all connections 
    // Client 1 signals: double value, uint8_t frame[2800]
    // Client 2 signals: double value
    // The monitor stored the signal value being sent from client 1, and
    // advanced the iterator to update the signal frame sent from client 1. 
    // Since the signal frame cannot fit into a single ethernet frame, the 
    // monitor will receive the first frame, and advance the offset to store
    // the second frame in address+offset. While sending the second frame, the 
    // the first client yields, waiting for ACK, client 2 takes control and 
    // and send an 8 byte packet with its only signal. Both the iterator and
    // the offset are now incorrect, hence we'll accessing an     
    // unauthorized/unwanted memory location. Thus, a need for an
    // independent offset and iterator for each connection
    // becomes neccessary.    
    map <uint64_t, connectionSignalIndex> _connectionSignalIndexMap;
    map <uint64_t, connectionSignalIndex> _multicastGroupSignalIndexMap;

    // Represents the checksum of the last packet received.
    unsigned _prevTcpChecksum;
    unsigned _prevIpv4Checksum;

    // Represents the number of strings that are yet to be handled in a signal
    int remainingStringsToHandle = 0;

    // Protocol logger instance
    VsiEthLogger *_ethLogger;

  public:
    const PayloadPrinter *dPayloadPrinter;

  private:
    unsigned updateSignalValue(
        VsiSignal* vsiSignal,
        const unsigned char* payloadData,
        unsigned payloadLen, unsigned &nextOffset, unsigned &nextIterator, uint64_t timeInNs, bool isMulticast = false, uint8_t groupId = 0 );

    unsigned updateSubSignalsValue(
        VsiSignal* vsiSignal,
        const unsigned char* payloadData,
        unsigned payloadLen, unsigned &nextOffset, unsigned &nextIterator, uint64_t timeInNs);
        
    template <typename IPV4PROT> void extractIpv4Payload(Ipv4Packet *ipPacket, uint64_t connectionId, uint64_t timeInNs);
    void extractRawEthernetPayload(const XlEtherPacketSnooper::EtherPacket* etherPacket, uint64_t connectionId, unsigned packetTotalNumBytes, uint64_t timeInNs);
    void extractEthernetPayload(unsigned char* payload, unsigned payloadSize, const std::vector<VsiSignal*>& signals, connectionSignalIndex &signalIndex, uint64_t timeInNs, bool isMulticast = false, uint8_t groupId = 0);
    void extractMulticastPayload(Ipv4Packet *ipPacket, uint8_t groupId, uint8_t srcComponentId, uint64_t timeInNs);

    std::string macArrayToString(const unsigned char* macAddress);
    std::string ipArrayToString(const unsigned char* ipAddress);
    
    // Multicast support helpers
    int  getMulticastGroupId(const XlEtherPacketSnooper::EtherPacket* packet);
    void processMulticastPacket(const XlEtherPacketSnooper::EtherPacket* packet, int groupId, uint64_t timeInNs);
    void processUnicastPacket(const XlEtherPacketSnooper::EtherPacket* packet, unsigned packetTotalNumBytes, uint64_t timeInNs);

    bool isMulticastMacAddress(const unsigned char macAddress[ETH_ADDR_NUM_BYTES]);
    bool isUnicastMacAddress(const unsigned char macAddress[ETH_ADDR_NUM_BYTES]);

  public:
    VsiEthMonitor();
    ~VsiEthMonitor();

    void write(const XlEtherPacketSnooper::EtherPacket *packet, unsigned packetTotalNumBytes, uint64_t timeInNs);
    void enableLogging(bool enable) override;
};

#endif // _VsiEthMonitor_h