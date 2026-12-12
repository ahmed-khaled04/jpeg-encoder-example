//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2026 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef VSI_ETH_TRANSPORT_ADAPTER_H
#define VSI_ETH_TRANSPORT_ADAPTER_H

#include "XlEtherPacketSnooper.h"

#include <cstdint>

typedef void (*VsiEthTransportRxCallbackType)(XlEtherPacketSnooper::EtherPacket* packet,
                                              unsigned packetNumBytes,
                                              void* context);

class VsiEthTransportAdapter
{
public:
    // Allows concrete adapters to be destroyed through the common interface.
    virtual ~VsiEthTransportAdapter() = default;

    // Registers the gateway callback used for received Ethernet frames.
    virtual void registerRxCallback(void* context, VsiEthTransportRxCallbackType callback) = 0;

    // Selects nonblocking transmission for raw TLM frames when supported.
    virtual void setUseNonBlockingTxForRaw(bool useNonBlocking) = 0;

    // Sends a gateway Ethernet packet through the selected transport.
    virtual void sendEtherPacket(XlEtherPacketSnooper::EtherPacket* packet,
                                 unsigned packetNumBytes,
                                 bool isRawEthernetGateway) = 0;

    // Sends a raw Ethernet frame through the selected transport.
    virtual void sendRawEthernetFrame(XlEtherPacketSnooper::EtherPacket* packet,
                                      unsigned packetNumBytes,
                                      bool isRawEthernetGateway) = 0;

    //---------------------------------------------------------------------
    // Method: yieldControl()
    // Yields according to the active Ethernet transport.
    //---------------------------------------------------------------------
    virtual void yieldControl() = 0;

    //---------------------------------------------------------------------
    // Method: advanceTimeNs()
    // Advances or waits for the active transport by the given duration.
    //---------------------------------------------------------------------
    virtual void advanceTimeNs(uint64_t durationNs) = 0;

    //---------------------------------------------------------------------
    // Method: getCurrentTimeNs()
    // Returns the current time from the active transport.
    //---------------------------------------------------------------------
    virtual uint64_t getCurrentTimeNs() = 0;

    //---------------------------------------------------------------------
    // Method: waitForActivity()
    // Waits for the active transport to signal receive-side activity.
    //---------------------------------------------------------------------
    virtual void waitForActivity() = 0;

    //---------------------------------------------------------------------
    // Method: notifyActivity()
    // Signals receive-side activity to the gateway's reply worker.
    //---------------------------------------------------------------------
    virtual void notifyActivity() = 0;

    // Indicates whether TCP data replies may bypass an outstanding ACK wait.
    virtual bool canReplyToTcpDataWithoutWaitingForOutstandingAck() const
    {
        return false;
    }

    // Indicates whether UDP packet-latency time should be advanced by the gateway.
    virtual bool shouldAdvanceTimeForUdpPacketLatency() const
    {
        return true;
    }

    // Returns any transport-specific TCP close propagation delay.
    virtual uint64_t getTcpClosePropagationDelayNs() const
    {
        return 0;
    }
};

#endif // VSI_ETH_TRANSPORT_ADAPTER_H
