//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2026 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//


#ifndef _VsiCanBusLogger_h
#define _VsiCanBusLogger_h

#include "VsiProtocolLogger.h"
#include "VsiDatabase.h"


class VsiCanBusLogger : public VsiProtocolLogger {
public:
    enum CanType { CAN, CANFD };

    VsiCanBusLogger(CanType type);
    virtual ~VsiCanBusLogger();
    
    // Implement schema generation for CAN/CAN-FD
    void generateSchema() override;
    
    // Unified log method — accepts pre-extracted fields from the monitor.
    // The monitor is responsible for extracting canId, dlc, data, etc.
    // from the protocol-specific config type.
    void logPacket(uint32_t canId, bool isStandardFrame,
                   uint8_t dlc, unsigned char *data, uint8_t dataLength,
                   uint64_t currentTimeInNs);
    
private:
    CanType _canType;
    std::string _canTypeStr; // "CAN" or "CANFD"
};

#endif // _VsiCanBusLogger_h
