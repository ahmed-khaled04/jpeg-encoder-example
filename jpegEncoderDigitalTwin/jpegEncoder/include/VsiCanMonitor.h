//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiCanMonitor_h
#define _VsiCanMonitor_h

#include "VsiMonitor.h"
#include "VsiBusProtocolMonitor.h"
#include "VsiCanBusLogger.h"
#include "VsiCanPacketTraits.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <sstream>

//_____________________                                         _______________
// class VsiCanMonitor \_______________________________________/ markma 22Nov22
//
// This class is responsible for capturing the CAN packet that propagates on 
// the CAN bus, update the signals in the database according to the read CAN
// packet, and display info about the CAN packet in case snooping is enabled.
//
// It's hooked to the analysis component of the TLM CAN bus, and converts the CAN
// packet captured into a VsiBusProtocolPacket struct pointer that's pushed into the
// _vsiCanPacketVector pointer.
//----------------------------------------------------------------------------
class VsiCanMonitor: public VsiMonitor
{
  private:
    VsiBusProtocolMonitor* dBusProtocolMonitor;
    VsiCanBusLogger* _canLogger;

  public:
    VsiCanMonitor();
    ~VsiCanMonitor();

    template <typename TPacket>
    void write(const TPacket& packet, uint64_t currentTimeInNs)
    {
        using CanTraits = VsiCanPacketTraits<TPacket>;

        uint64_t dataOnBus = CanTraits::getPayload(packet);
        const uint8_t dataLength = CanTraits::getDataLength(packet);
        const uint32_t canId = CanTraits::getCanId(packet);
        const bool isExtendedFrame = CanTraits::isExtendedFrame(packet);

        if (dDisplayPacket)
        {
            char messageBuffer[1024];
            strcpy(messageBuffer, "CAN-INFO: ");
            CanTraits::print(messageBuffer + strlen(messageBuffer), packet, true);
            sprintf(messageBuffer + strlen(messageBuffer), " @%lld ns\n", currentTimeInNs);
            VSI_INFO(MSG_VSI_CAN_MONITOR, messageBuffer);
        }

        if (dEnableLogging)
        {
            unsigned char payloadBytes[sizeof(dataOnBus)] = {};
            const uint8_t payloadLength = static_cast<uint8_t>(
                std::min<std::size_t>(dataLength, sizeof(payloadBytes)));
            std::memcpy(payloadBytes, &dataOnBus, payloadLength);
            _canLogger->logPacket(canId, !isExtendedFrame, dataLength,
                                  payloadBytes, payloadLength, currentTimeInNs);
        }

        VsiBusProtocolPacketId* vsiProtocolId = isProtocolIdExistInMap(canId);
        if (vsiProtocolId == nullptr)
        {
            VSI_WARN(MSG_VSI_CAN_MONITOR,
                     "Received ID (0x%x) not found in the VSI Signals Database\n",
                     canId);
            return;
        }

        dBusProtocolMonitor->write(reinterpret_cast<unsigned char*>(&dataOnBus),
                                   canId, vsiProtocolId, currentTimeInNs);
    }

    VsiBusProtocolPacketId* isProtocolIdExistInMap(uint32_t protocolId);
    void enableLogging(bool enable) override;
};

#endif // _VsiCanMonitor_h
