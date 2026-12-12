//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2026 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef VSI_CAN_FD_SILKIT_TRANSPORT_ADAPTER_H
#define VSI_CAN_FD_SILKIT_TRANSPORT_ADAPTER_H

#include "VsiCanFdSilkitPacketTraits.h"
#include "VsiCanFdTransportAdapter.h"
#include "VsiSilkitSession.h"

#include "silkit/services/can/all.hpp"

#include <cstdint>
#include <vector>

class VsiCanFdSilkitTransportAdapter: public VsiCanFdTransportAdapter
{
public:
    using PacketType   = SilKit::Services::Can::CanFrame;
    using PacketTraits = VsiCanFdPacketTraits<PacketType>;

private:
    VsiSilKitSession* dSession;
    SilKit::Services::Can::ICanController* dCanController;
    PacketType dTxCanPacket;
    std::vector<uint8_t> dTxPayloadStorage;
    std::vector<uint8_t> dRxPayloadStorage;
    uint8_t dRxDataLength;
    bool dIsFireAndForget;
    void* dCallbackContext;
    VsiCanFdTransportRxCallbackType dRxCallback;

public:
    VsiCanFdSilkitTransportAdapter(VsiSilKitSession* session, const char* portName, const char* networkName);
    virtual ~VsiCanFdSilkitTransportAdapter();

    void sendCanPacket() override;
    void registerRxCallback(void* context, VsiCanFdTransportRxCallbackType callback) override;
    void enableFireAndForget(bool enable) override;
    void setCanId(uint32_t canId, bool isExtendedFrameId) override;
    void setDataLengthInBits(uint16_t dataLengthInBits) override;
    void clearCanPayload() override;
    unsigned char* getTxDataPointer() override;
    unsigned char* getRxDataPointer() override;
    uint8_t getRxDataLength() const override;

private:
    void onCanFrameReceived(const SilKit::Services::Can::CanFrameEvent& event);
};

#endif // VSI_CAN_FD_SILKIT_TRANSPORT_ADAPTER_H
