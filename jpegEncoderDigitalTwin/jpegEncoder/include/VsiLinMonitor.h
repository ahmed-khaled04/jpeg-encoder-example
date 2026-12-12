//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2025 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiLinMonitor_h
#define _VsiLinMonitor_h

#include "VsiTlmMonitor.h"

#include "VtlTlmLinCommon.h"
#include "VsiBusProtocolMonitor.h"

#define CHECKSUM_SIZE 1
//_____________________                                         _______________
// class VsiLinMonitor \_______________________________________/ loaali 8Dec24
//
// This class is responsible for capturing the LIN packet that propagates on 
// the LIN bus, update the signals in the database according to the read LIN
// packet, and display info about the LIN packet in case snooping is enabled.
//
// It's hooked to the analysis component of the TLM LIN bus, and converts the
// LIN packet captured into a VsiBusProtocolPacket struct pointer that's pushed into
// the _vsiLinPacketVector pointer.
//----------------------------------------------------------------------------

class VsiLinMonitor: public VsiTlmMonitor
{
  private:
    VsiBusProtocolMonitor* dBusProtocolMonitor;

  public:
    //---------------------------------------------------------
    // Constructors/Destructors
    VsiLinMonitor(sc_module_name name);
    ~VsiLinMonitor();

    // registered to the TLM Analysis component of the TLM LIN bus to capture
    // all the packets propagating on the bus.
    void write( const tlm::tlm_generic_payload &trans) override;
    VsiBusProtocolPacketId* isProtocolIdExistInMap(uint32_t protocolId);

};

#endif // _VsiLinFdMonitor_h
