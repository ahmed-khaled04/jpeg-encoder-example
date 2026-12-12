#ifndef VSI_CAN_TLM_PACKET_TRAITS_H
#define VSI_CAN_TLM_PACKET_TRAITS_H

#include "VsiCanPacketTraits.h"
#include "VtlTlmCanConfig.h"

#include <cstdint>

template <>
struct VsiCanPacketTraits <VtlTlmCanConfig> 
{ 
    using PacketType = VtlTlmCanConfig; 
	
    static uint32_t getCanId(const PacketType& config) 
    { 
        if (config.getFrameMsgIdType() == 0)
        {
            return static_cast<uint32_t>(config.getFrameBaseMsgId());
        }
        return (config.getFrameBaseMsgId() & 0x7FFU)
             | ((config.getFrameExtdMsgId() & 0x3FFFFU) << 11);
    } 

    static void setCanId(PacketType& config, uint32_t canId, bool isExtendedFrameId)
    {
        if (isExtendedFrameId)
        {
            config.setFrameMsgIdType(1);
            config.setFrameBaseMsgId(static_cast<uint16_t>(canId & 0x7FF));
            config.setFrameExtdMsgId((canId >> 11) & 0x3FFFF);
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

    static uint8_t getFrameType(const PacketType& config)
    {
        return static_cast<uint8_t>(config.getFrameType());
    }

    static uint64_t getPayload(const PacketType& config)
    {
        return const_cast<PacketType&>(config).getDataPayload();
    }

	static void setPayload(PacketType& config, uint64_t payload) 
    { 
        config.setDataPayload(payload); 
    } 

	static void copyPacket(PacketType& destination, const PacketType& source) 
    { 
		destination.set_raw_sideband_config(
        const_cast<PacketType&>(source).get_raw_sideband_config());
    }

    static void print(char* buffer, const PacketType& config, bool isVerbose)
    {
        const_cast<PacketType&>(config).print(buffer, isVerbose);
    }
};

#endif // VSI_CAN_TLM_PACKET_TRAITS_H
