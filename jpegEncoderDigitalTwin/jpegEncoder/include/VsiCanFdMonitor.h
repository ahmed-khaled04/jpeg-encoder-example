//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2024 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiCanFdMonitor_h
#define _VsiCanFdMonitor_h

#include "VsiMonitor.h"
#include "VsiBusProtocolMonitor.h"
#include "VsiCanBusLogger.h"
#include "VsiCanFdPacketTraits.h"

#include <cstdint>
#include <iomanip>
#include <sstream>

//_____________________                                         _______________
// class VsiCanFdMonitor \_______________________________________/ loaali 8Dec24
//
// This class is responsible for capturing the CAN packet that propagates on 
// the CAN bus, update the signals in the database according to the read CAN
// packet, and display info about the CAN packet in case snooping is enabled.
//
// It's hooked to the analysis component of the TLM CAN bus, and converts the CAN
// packet captured into a VsiBusProtocolPacket struct pointer that's pushed into the
// _vsiCanPacketVector pointer.
//----------------------------------------------------------------------------

class VsiCanFdMonitor: public VsiMonitor
{
  private:
    VsiBusProtocolMonitor* dBusProtocolMonitor;
    VsiCanBusLogger* _canFdLogger;

  public:
    VsiCanFdMonitor();
    ~VsiCanFdMonitor();

    template <typename TPacket>
    void write(const TPacket& packet,
               unsigned char* dataOnBus,
               uint8_t dataLength,
               uint64_t currentTimeInNs)
    {
        using CanFdTraits = VsiCanFdPacketTraits<TPacket>;

        const uint32_t canId = CanFdTraits::getCanId(packet);
        const uint8_t dlc = CanFdTraits::getDataLength(packet);
        const bool isExtendedFrame = CanFdTraits::isExtendedFrame(packet);

        if (dataOnBus == nullptr)
        {
            VSI_WARN(MSG_VSI_CANFD_MONITOR,
                     "Received a CAN-FD transaction with no payload data\n");
            return;
        }

        if (dDisplayPacket)
        {
            char messageBuffer[1024];
            strcpy(messageBuffer, "CANFD-INFO: ");
            CanFdTraits::print(
                messageBuffer + strlen(messageBuffer),
                packet,
                dataOnBus,
                dataLength);
            sprintf(messageBuffer + strlen(messageBuffer), " @%lld ns\n", currentTimeInNs);
            VSI_INFO(MSG_VSI_CANFD_MONITOR, messageBuffer);
        }

        if (dEnableLogging)
        {
            _canFdLogger->logPacket(canId, !isExtendedFrame, dlc, dataOnBus,
                                    dataLength, currentTimeInNs);
        }

        VsiBusProtocolPacketId* vsiProtocolId = isProtocolIdExistInMap(canId);
        if (vsiProtocolId == nullptr)
        {
            VSI_WARN(MSG_VSI_CANFD_MONITOR,
                     "Received ID (0x%x) not found in the VSI Signals Database\n",
                     canId);
            return;
        }

        dBusProtocolMonitor->write(dataOnBus, canId, vsiProtocolId, currentTimeInNs);
    }

    VsiBusProtocolPacketId* isProtocolIdExistInMap(uint32_t protocolId);
    void enableLogging(bool enable) override;
};

#endif // _VsiCanFdMonitor_h
