//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiRouteAxiInterruptPortalInterface_h
#define _VsiRouteAxiInterruptPortalInterface_h

#include "XlTlmConduitPkg.h"

#include "VsiRouteAxiCommonPortalInterface.h"

using namespace XlVip;
using namespace XlTlm;

//_________________________________________                   ________________
// class VsiRouteAxiInterruptPortalInterface \_________________/ markma 3-7-22
//----------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Title: class VsiRouteAxiInterruptPortalInterface: AXI interrupt portal interface
//                                              to the VsiRoute automotive bus
// ---------------------------------------------------------------------------
//
// The ~class VsiRouteAxiInterruptPortalInterface~ is a TLM-2.0 compliant SystemC
// model that implements the VsiRoute portal interface of an AXI interrupt signal.
//
// This class listens to interrupts triggered in the RTL side and redirects
// these interrupts to the VsiRoute Automotive bus on the defined channel.
//----------------------------------------------------------------------------

class VsiRouteAxiInterruptPortalInterface : public VsiRouteAxiCommonPortalInterface {

    SC_HAS_PROCESS(VsiRouteAxiInterruptPortalInterface);

  public:
    XlTlmInitiatorConduit<VsiRouteAxiInterruptPortalInterface> rxInterruptSocket;

  private:
    struct IvnNodeXProtocol AXISendMsg;

  public:
    //-------------------------------------------
    // Constructors/Destructors

    VsiRouteAxiInterruptPortalInterface(
        sc_module_name name, int portId, uint8_t XProtocolCh );

    ~VsiRouteAxiInterruptPortalInterface();

  private:
    // -------------------------------------------------------------
    // Topic: TLM-2.0 target required transport virtual function
    // -------------------------------------------------------------
    //
    // | ::nbTransportFw()
    //
    // This is the TLM-2.0 compliant ~transport~ function required to be
    // registered with TLM-2.0 target socket, ~rxInterruptSocket~.
    //
    // This function is only used to receive the interrupt notifications from
    // the non-blocking interrupt monitor transactor.
    //---------------------------------------------------------
    tlm_sync_enum nbTransportFw(
        tlm_generic_payload &trans, tlm_phase &phase
        /*, unsigned long long *delay*/ );

};


#endif // _VsiRouteAxiInterruptPortalInterface_h
