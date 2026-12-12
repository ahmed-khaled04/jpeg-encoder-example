//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2026 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef VSI_ETH_SILKIT_TRANSPORT_ADAPTER_H
#define VSI_ETH_SILKIT_TRANSPORT_ADAPTER_H

#include "VsiEthTransportAdapter.h"
#include "VsiSilkitSession.h"
#include "silkit/services/ethernet/all.hpp"

#include <condition_variable>
#include <cstdint>
#include <mutex>

class VsiEthSilKitTransportAdapter : public VsiEthTransportAdapter
{
public:
    using EthernetFrameEvent = SilKit::Services::Ethernet::EthernetFrameEvent;

private:
    VsiSilKitSession* dSession;
    SilKit::Services::Ethernet::IEthernetController* dEthernetController;
    
    void* dCallbackContext;
    VsiEthTransportRxCallbackType dRxCallback;

public:
    VsiEthSilKitTransportAdapter(VsiSilKitSession* session,
                                 const char* controllerName,
                                 const char* networkName);
    ~VsiEthSilKitTransportAdapter() override = default;

    void registerRxCallback(void* context, VsiEthTransportRxCallbackType callback) override;
    void setUseNonBlockingTxForRaw(bool useNonBlocking) override;
    
    void sendEtherPacket(XlEtherPacketSnooper::EtherPacket* packet, unsigned packetNumBytes, bool isRawEthernetGateway) override;
    void sendRawEthernetFrame(XlEtherPacketSnooper::EtherPacket* packet, unsigned packetNumBytes, bool isRawEthernetGateway) override;
    
    void yieldControl() override;
    void advanceTimeNs(uint64_t durationNs) override;
    uint64_t getCurrentTimeNs() override;
    void waitForActivity() override;
    void notifyActivity() override;

    // SilKit can process peer ACKs while an outgoing data ACK is pending.
    bool canReplyToTcpDataWithoutWaitingForOutstandingAck() const override;

    // SilKit simulation steps provide the timing for UDP packet delivery.
    bool shouldAdvanceTimeForUdpPacketLatency() const override
    {
        return false;
    }

    // Waits for the Ethernet close propagation interval in virtual time.
    uint64_t getTcpClosePropagationDelayNs() const override
    {
        return 1000000000;
    }

private:
    void onEthernetFrameReceived(const EthernetFrameEvent& event);

    std::mutex dActivityMutex;
    std::condition_variable dActivityCondition;
    bool dActivityPending{false};
};

#endif // VSI_ETH_SILKIT_TRANSPORT_ADAPTER_H
