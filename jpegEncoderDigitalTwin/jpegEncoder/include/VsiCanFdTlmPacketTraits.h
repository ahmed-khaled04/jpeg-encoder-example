#ifndef VSI_CAN_FD_TLM_PACKET_TRAITS_H
#define VSI_CAN_FD_TLM_PACKET_TRAITS_H

#include "VsiCanFdPacketTraits.h"
#include "VtlTlmCanFdConfig.h"

#include <algorithm>
#include <cstdint>
#include <cstring>

template <>
struct VsiCanFdPacketTraits<VtlTlmCanFdConfig>
{

    using PacketType = VtlTlmCanFdConfig;

    static uint32_t getCanId(const PacketType& config)
    {
        if (config.getFrameMsgIdType() == 0)
        {
            return static_cast<uint32_t>(config.getFrameBaseMsgId());
        }

        return (static_cast<uint32_t>(config.getFrameBaseMsgId()) & 0x7FFU)
            | ((static_cast<uint32_t>(config.getFrameExtdMsgId()) & 0x3FFFFU) << 11);
    }

    static void setCanId(PacketType& config, uint32_t canId, bool isExtendedFrameId)
    {
        if (isExtendedFrameId)
        {
            config.setFrameMsgIdType(1);
            config.setFrameBaseMsgId(static_cast<uint16_t>(canId & 0x7FFU));
            config.setFrameExtdMsgId((canId >> 11) & 0x3FFFFU);
        }
        else
        {
            config.setFrameMsgIdType(0);
            config.setFrameBaseMsgId(static_cast<uint16_t>(canId));
            config.setFrameExtdMsgId(0);
        }
    }

    static bool isExtendedFrame(const PacketType& config)
    {
        return config.getFrameMsgIdType() != 0;
    }

    static uint8_t getDataLength(const PacketType& config)
    {
        return config.getDataLength();
    }

    static void setDataLength(PacketType& config, uint8_t dataLength)
    {
        config.setDataLength(dataLength);
    }

    static void setDataLengthInBits(PacketType& config, uint16_t dataLengthInBits)
    {
        unsigned int dataLength = static_cast<unsigned int>((dataLengthInBits + 7U) / 8U);
        VtlTlmCanFdConfig::encodeDlc(dataLength);
        config.setDataLength(static_cast<uint8_t>(dataLength));
    }

    static uint8_t getFrameType(const PacketType& config)
    {
        return static_cast<uint8_t>(config.getFrameType());
    }

    static uint8_t getFrameEdlType(const PacketType& config)
    {
        return static_cast<uint8_t>(config.getFrameEdlType());
    }

    static uint8_t getFrameBrsType(const PacketType& config)
    {
        return static_cast<uint8_t>(config.getFrameBrsType());
    }

    static std::size_t copyPayload(
        const PacketType&,
        const unsigned char* source,
        std::size_t sourceSize,
        unsigned char* destination,
        std::size_t destinationSize)
    {
        const std::size_t bytesToCopy = std::min(sourceSize, destinationSize);
        if (bytesToCopy != 0U && source != nullptr && destination != nullptr)
        {
            std::memcpy(destination, source, bytesToCopy);
        }
        return (source != nullptr && destination != nullptr) ? bytesToCopy : 0U;
    }

    static void print(
        char* buffer,
        const PacketType& config,
        unsigned char* payload,
        uint8_t payloadLength)
    {
        const_cast<PacketType&>(config).print(buffer, payload, payloadLength);
    }
};

#endif // VSI_CAN_FD_TLM_PACKET_TRAITS_H