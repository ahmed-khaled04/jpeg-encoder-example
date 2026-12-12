//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2026 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiPointToPointProtocolMonitor_h
#define _VsiPointToPointProtocolMonitor_h

#include "VsiTlmMonitor.h"
#include "systemc.h"
#include "tlm.h"
#include <algorithm>

#define CHECKSUM_SIZE 1

enum PointToPointProtocolType 
{
    ETHERNET_PROTOCOL,
    SPI_PROTOCOL,
    GENERIC_PAYLOAD_PROTOCOL
};

//______________________________________                                 _______________
// class VsiPointToPointProtocolMonitor \_______________________________/ satarek 8Jan2026
class VsiPointToPointProtocolMonitor
{
  private:
    const char* msgId;
    PointToPointProtocolType dProtocolType;

  public:
    VsiPointToPointProtocolMonitor(sc_module_name name, PointToPointProtocolType protocolType);
    ~VsiPointToPointProtocolMonitor();

    void setSignalValue(
        VsiSignal* vsiSignal,
        unsigned *numberOfBytesLeftToRead,
        unsigned char** dataToRead);

};
#endif
