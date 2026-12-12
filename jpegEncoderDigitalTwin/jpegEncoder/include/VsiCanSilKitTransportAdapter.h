//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2026 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef VSI_CAN_SILKIT_TRANSPORT_ADAPTER_H
#define VSI_CAN_SILKIT_TRANSPORT_ADAPTER_H

#include "VsiCanTransportAdapter.h"
#include "VsiCanSilkitPacketTraits.h"
#include "VsiSilkitSession.h"

#include "silkit/services/can/all.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

class VsiCanSilKitTransportAdapter: public VsiCanTransportAdapter
{
public:
    using PacketType   = SilKit::Services::Can::CanFrame;
    using PacketTraits = VsiCanPacketTraits<PacketType>;

private:
    VsiSilKitSession* dSession;
    SilKit::Services::Can::ICanController* dCanController;
    PacketType dTxCanPacket;
    std::vector<uint8_t> dTxPayloadStorage;
    bool dIsFireAndForget;
    void* dCallbackContext;
    VsiCanTransportRxCallbackType dRxCallback;

public:
    VsiCanSilKitTransportAdapter(VsiSilKitSession* session, const char* portName, const char* networkName);
    virtual ~VsiCanSilKitTransportAdapter();

    void sendCanPacket() override;
    void registerRxCallback(void* context, VsiCanTransportRxCallbackType callback) override;
    void enableFireAndForget(bool enable) override;
    void setCanId(uint32_t canId, bool isExtendedFrameId) override;
    void setDataLengthInBits(uint16_t dataLengthInBits) override;
    void setCanPayload(uint64_t payload) override;
    uint64_t getTxPayload() const override;

private:
    void onCanFrameReceived(const SilKit::Services::Can::CanFrameEvent& event);
};

#endif // VSI_CAN_SILKIT_TRANSPORT_ADAPTER_H
