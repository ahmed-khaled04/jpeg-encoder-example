#ifndef VSI_CAN_FD_TRANSPORT_ADAPTER_H
#define VSI_CAN_FD_TRANSPORT_ADAPTER_H

#include <cstdint>

#ifndef CAN_FD_PAYLOAD_NUM_BYTES
#define CAN_FD_PAYLOAD_NUM_BYTES 64
#endif

typedef void (*VsiCanFdTransportRxCallbackType)(const void* packet, void* context);

class VsiCanFdTransportAdapter
{
public:
    virtual ~VsiCanFdTransportAdapter() {}

    virtual void sendCanPacket() = 0;
    virtual void registerRxCallback(void* context, VsiCanFdTransportRxCallbackType callback) = 0;
    virtual void enableFireAndForget(bool enable) = 0;
    virtual void setCanId(uint32_t canId, bool isExtendedFrameId) = 0;
    virtual void setDataLengthInBits(uint16_t dataLengthInBits) = 0;
    virtual void clearCanPayload() = 0;
    virtual unsigned char* getTxDataPointer() = 0;
    virtual unsigned char* getRxDataPointer() = 0;
    virtual uint8_t getRxDataLength() const = 0;
};

#endif // VSI_CAN_FD_TRANSPORT_ADAPTER_H
