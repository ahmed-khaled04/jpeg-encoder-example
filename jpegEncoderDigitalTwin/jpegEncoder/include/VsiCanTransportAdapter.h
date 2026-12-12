//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2026 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef VSI_CAN_TRANSPORT_ADAPTER_H
#define VSI_CAN_TRANSPORT_ADAPTER_H

#include <cstddef>
#include <cstdint>

typedef void (*VsiCanTransportRxCallbackType)(const void* packet, uint64_t payload, void* context);

class VsiCanTransportAdapter
{
public:
    virtual ~VsiCanTransportAdapter(){}

    virtual void sendCanPacket() = 0;
    virtual void registerRxCallback(void* context, VsiCanTransportRxCallbackType callback) = 0;
    virtual void enableFireAndForget(bool enable) = 0;
    virtual void setCanId(uint32_t canId, bool isExtendedFrameId) = 0;
    virtual void setDataLengthInBits(uint16_t dataLengthInBits) = 0;
    virtual void setCanPayload(uint64_t payload) = 0;

    virtual uint64_t getTxPayload() const = 0;
};

#endif // VSI_CAN_TRANSPORT_ADAPTER_H
