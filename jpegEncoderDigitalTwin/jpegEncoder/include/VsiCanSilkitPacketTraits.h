#ifndef VSI_CAN_SILKIT_PACKET_TRAITS_H
#define VSI_CAN_SILKIT_PACKET_TRAITS_H

#include "VsiCanPacketTraits.h"

#include "silkit/services/can/all.hpp"

#include <cstdint>
#include <cstdio>
#include <cstring>

template <>
struct VsiCanPacketTraits <SilKit::Services::Can::CanFrame>
{
    using PacketType = SilKit::Services::Can::CanFrame;

private:
    // Bit mask for the SilKit Identifier Extension flag.
    // Set when the CAN frame uses an extended identifier;
    // clear when it uses a standard/base identifier.
    static constexpr uint32_t IDE_FLAG = static_cast<uint32_t>(SilKit::Services::Can::CanFrameFlag::Ide);
    // Bit mask for the SilKit Remote Transmission Request flag.
    // Set for a remote frame; clear for a regular data frame.
    static constexpr uint32_t RTR_FLAG = static_cast<uint32_t>(SilKit::Services::Can::CanFrameFlag::Rtr);

public:
    static uint32_t getCanId(const PacketType& frame)
    {
        return frame.canId;
    }

    static void setCanId(PacketType& frame, uint32_t canId, bool isExtendedFrameId)
    {
        frame.canId = canId;

        auto flags = static_cast<uint32_t>(frame.flags);

        if (isExtendedFrameId)
        {
            flags |= IDE_FLAG;
        }
        else
        {
            flags &= ~IDE_FLAG;
        }

        frame.flags = static_cast<SilKit::Services::Can::CanFrameFlagMask>(flags);
    }

    static bool isExtendedFrame(const PacketType& frame)
    {
        return (static_cast<uint32_t>(frame.flags) & IDE_FLAG) != 0U;
    }

    static uint8_t getDataLength(const PacketType& frame)
    {
        return static_cast<uint8_t>(frame.dlc);
    }

    static void setDataLength(PacketType& frame, uint8_t dataLength)
    {
        frame.dlc = dataLength;
    }

    static uint8_t getFrameType(const PacketType& frame)
    {
        return (static_cast<uint32_t>(frame.flags) & RTR_FLAG) != 0U? 1U : 0U;
    }

    static uint64_t getPayload(const PacketType& frame)
    {
        uint64_t payload = 0;
        const std::size_t bytesToCopy = frame.dataField.size() < sizeof(payload)? frame.dataField.size() : sizeof(payload);

        if (frame.dataField.data() != nullptr)
        {
            std::memcpy(&payload, frame.dataField.data(), bytesToCopy);
        }

        return payload;
    }

    static void setPayload(PacketType& packet, uint64_t payload)
    {
        if (packet.dataField.data() == nullptr)
        {
            return;
        }
        const std::size_t bytesToCopy = packet.dataField.size() < sizeof(payload)? packet.dataField.size() : sizeof(payload);
        auto* writableData = const_cast<uint8_t*>(packet.dataField.data());
        std::memcpy(writableData, &payload, bytesToCopy);
    }

    static void copyPacket(PacketType& destination, const PacketType& source)
    {
        destination = source;
    }

    static void print(char* buffer, const PacketType& frame, bool byteRepresent = false)
    {
        const bool isExtended = isExtendedFrame(frame);
        const uint32_t baseId = isExtended ? (frame.canId & 0x7FF) : frame.canId;
        const uint32_t extendedId = isExtended ? ((frame.canId >> 11) & 0x3FFFF) : 0;
        uint64_t messageCounter = std::sprintf(buffer, "baseId=%d(0x%x) extId=%d(0x%x) isRemote=%d isExtId=%d",
                                                static_cast<int>(baseId), static_cast<unsigned int>(baseId),
                                                static_cast<int>(extendedId), static_cast<unsigned int>(extendedId),
                                                static_cast<int>(getFrameType(frame)), static_cast<int>(isExtended));

        const uint8_t dataLength = getDataLength(frame);
        const uint64_t data = getPayload(frame);

        if (byteRepresent && dataLength != 0)
        {
            const unsigned char* dataPtr = reinterpret_cast<const unsigned char*>(&data);
            messageCounter += std::sprintf(buffer + messageCounter, " dataLength=%d data=[", dataLength);

            for (int i = 0; i < dataLength - 1; ++i)
            {
                messageCounter += std::sprintf(buffer + messageCounter, "0x%x ", dataPtr[i]);
            }

            messageCounter += std::sprintf(buffer + messageCounter, "0x%x]", dataPtr[dataLength - 1]);
        }
        else if (dataLength != 0)
        {
            messageCounter += std::sprintf(buffer + messageCounter, " dataLength=%d data=0x%016llx",
                                           dataLength, static_cast<unsigned long long>(data));
        }
    }
};

#endif // VSI_CAN_SILKIT_PACKET_TRAITS_H