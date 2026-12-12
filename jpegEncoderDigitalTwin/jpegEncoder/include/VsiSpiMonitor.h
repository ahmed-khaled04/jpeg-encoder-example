//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2025 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiSpiMonitor_h
#define _VsiSpiMonitor_h

#include "VsiTlmMonitor.h"
#include "VtlTlmSpiConfig.h"
#include "VsiPointToPointProtocolMonitor.h"

//_____________________                                         _______________
// class VsiSpiMonitor \_______________________________________/ aelashry 20Jun24
//
// This class is responsible for capturing the SPI packet that propagates on 
// the SPI bus, update the signals in the database according to the read SPI
// packet, and display info about the SPI packet in case snooping is enabled.
//----------------------------------------------------------------------------

class VsiSpiMonitor: public VsiTlmMonitor
{
  private:
    uint8_t connectionId;
    VsiPointToPointProtocolMonitor* pointToPointProtocolMonitor;

  public:
    //---------------------------------------------------------
    // Constructors/Destructors
    VsiSpiMonitor(sc_module_name name, uint8_t connectionId);
    ~VsiSpiMonitor();

    void write(const tlm::tlm_generic_payload &trans) override;
    void print(char* messageBuffer, const tlm::tlm_generic_payload &trans);
    bool isSlaveSelectorExistInMap(const std::pair<int, std::string> &key);
};

#endif // _VsiSpiFdMonitor_h
