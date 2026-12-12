#ifndef VSI_CAN_FD_SILKIT_PACKET_TRAITS_H
#define VSI_CAN_FD_SILKIT_PACKET_TRAITS_H

#include "VsiCanFdPacketTraits.h"

#include "silkit/services/can/all.hpp"

#include <cstddef>
#include <cstdint>
#include <cstdio>

template <>
struct VsiCanFdPacketTraits<SilKit::Services::Can::CanFrame>
{
    using PacketType = SilKit::Services::Can::CanFrame;

    static uint32_t getCanId(const PacketType& frame)
    {
        return frame.canId;
    }

    static void setCanId(PacketType& frame, uint32_t canId, bool isExtendedFrameId)
    {
        frame.canId = canId;
        uint32_t flags = static_cast<uint32_t>(frame.flags);
        const uint32_t ide = static_cast<uint32_t>(SilKit::Services::Can::CanFrameFlag::Ide);

        if (isExtendedFrameId)
        {
            flags |= ide;
        }
        else
        {
            flags &= ~ide;
        }

        frame.flags = static_cast<SilKit::Services::Can::CanFrameFlagMask>(flags);
    }

    static bool isExtendedFrame(const PacketType& frame)
    {
        return (static_cast<uint32_t>(frame.flags)
            & static_cast<uint32_t>(SilKit::Services::Can::CanFrameFlag::Ide)) != 0U;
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
        return (static_cast<uint32_t>(frame.flags)
            & static_cast<uint32_t>(SilKit::Services::Can::CanFrameFlag::Rtr)) != 0U ? 1U : 0U;
    }

    static uint8_t getFrameEdlType(const PacketType& frame)
    {
        return (static_cast<uint32_t>(frame.flags)
            & static_cast<uint32_t>(SilKit::Services::Can::CanFrameFlag::Fdf)) != 0U ? 1U : 0U;
    }

    static uint8_t getFrameBrsType(const PacketType& frame)
    {
        return (static_cast<uint32_t>(frame.flags)
            & static_cast<uint32_t>(SilKit::Services::Can::CanFrameFlag::Brs)) != 0U ? 1U : 0U;
    }

    static void print(
        char* buffer,
        const PacketType& frame,
        const unsigned char* payload,
        uint8_t payloadLength)
    {
        const bool isExtended = isExtendedFrame(frame);
        const uint32_t baseId = isExtended ? (frame.canId & 0x7FF) : frame.canId;
        const uint32_t extendedId = isExtended ? ((frame.canId >> 11) & 0x3FFFF) : 0;

        std::size_t printed = static_cast<std::size_t>(std::sprintf(
            buffer,
            "baseId=%d(0x%x) extId=%d(0x%x) isRemote=%d isExtId=%d "
            "edl=%d brs=%d dlc=%d",
            static_cast<int>(baseId), static_cast<unsigned int>(baseId),
            static_cast<int>(extendedId), static_cast<unsigned int>(extendedId),
            static_cast<int>(getFrameType(frame)),
            static_cast<int>(isExtended),
            static_cast<int>(getFrameEdlType(frame)),
            static_cast<int>(getFrameBrsType(frame)),
            static_cast<int>(getDataLength(frame))));

        if (payload != nullptr && payloadLength != 0)
        {
            printed += static_cast<std::size_t>(std::sprintf(buffer + printed, " dataLength=%d data=[", static_cast<int>(payloadLength)));

            for (std::size_t i = 0; i + 1 < payloadLength; ++i)
            {
                printed += static_cast<std::size_t>(std::sprintf(buffer + printed, "0x%x ", static_cast<unsigned int>(payload[i])));
            }
            std::sprintf(buffer + printed, "0x%x]", static_cast<unsigned int>(payload[payloadLength - 1U]));
        }
    }
};

#endif // VSI_CAN_FD_SILKIT_PACKET_TRAITS_H