//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2026 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiBusProtocolMonitor_h
#define _VsiBusProtocolMonitor_h

#include "VsiDatabase.h"
#include <bitset>
#include <algorithm>
#include <cmath>

#define CHECKSUM_SIZE 1

enum ProtocolType 
{
    LIN_PROTOCOL,
    CAN_PROTOCOL,
    CANFD_PROTOCOL
};

//_____________________                                         _______________
// class VsiBusProtocolMonitor \_______________________________/ satarek 8Jan2026
class VsiBusProtocolMonitor
{
  private:
    std::vector <VsiBusProtocolPacket*> *_vsiProtocolPacketVector;
    const char* msgId;
    ProtocolType dProtocolType;

    void setProtocolPacketsDataInVector(
        int componentNumber,
        std::vector <VsiBusProtocolPacket*> *vsiProtocolPacketVector,
        unsigned char* dataOnBus,
        unsigned long long currentTime);

    void setSignalValue(
        VsiSignal* vsiSignal,
        uint16_t startBit,
        uint16_t bitSize,
        unsigned char* dataOnBus,
        unsigned long long currentTime);

    void readVariableBits(
        unsigned char* dataOnBus,
        unsigned char* dataToRead,
        uint16_t startBit,
        uint16_t bitSize);

  public:
    VsiBusProtocolMonitor(ProtocolType protocolType);
    ~VsiBusProtocolMonitor();

    // Updates the database with the read packet data
    void write(unsigned char* dataOnBus, uint32_t protocolId, VsiBusProtocolPacketId* vsiProtocolId, unsigned long long currentTime);

};
#endif
