//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiRouteAxiMasterPortalInterface_h
#define _VsiRouteAxiMasterPortalInterface_h

#include "VsiRouteAxiCommonPortalInterface.h"

//______________________________________                      ________________
// class VsiRouteAxiMasterPortalInterface \____________________/ markma 2-17-22
//----------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Title: class VsiRouteAxiMasterPortalInterface: AXI master portal interface to
//                                           the VsiRoute automotive bus
// ---------------------------------------------------------------------------
//
// The ~class VsiRouteAxiMasterPortalInterface~ is a TLM-2.0 compliant SystemC model
// that implements the VsiRoute portal interface of an AXI master.
//
// This class inherits the common AXI objects and methods from the
// VsiRouteAxiCommonPortalInterface and consists mainly of a simple initiator
// socket that should be connected to the TLM VTL AXI master transactor and
// a flag that determines whether the portal should wait for rtos interrupts
// before sending packets to the RTL side or not.
//
// A SC_THREAD is also defined to redirect AXI master packets from the VsiRoute bus
// to the TLM backplane and send back the received response to the VsiRoute bus.
//----------------------------------------------------------------------------

class VsiRouteAxiMasterPortalInterface : public VsiRouteAxiCommonPortalInterface {

    SC_HAS_PROCESS(VsiRouteAxiMasterPortalInterface);

  public:
    tlm_utils::simple_initiator_socket<VsiRouteAxiMasterPortalInterface, 32> txFrameSocket;

  private:
    unsigned char *dTransData;

  public:
    //-------------------------------------------
    // Constructors/Destructors

    VsiRouteAxiMasterPortalInterface(
        sc_module_name name,
        int portId,
      uint8_t XProtocolCh );

    ~VsiRouteAxiMasterPortalInterface();

  private:
    // This is the main thread that consumes the AXI requests received on the
    // dMasterRequestQ and handles the packet until it reaches the RTL side
    void handleMasterRequests();
};

#endif // _VsiRouteAxiMasterPortalInterface_h
