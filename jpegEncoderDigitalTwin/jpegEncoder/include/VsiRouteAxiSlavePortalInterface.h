//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiRouteAxiSlavePortalInterface_h
#define _VsiRouteAxiSlavePortalInterface_h

#include "VsiRouteAxiCommonPortalInterface.h"

//_____________________________________                       ________________
// class VsiRouteAxiSlavePortalInterface \_____________________/ markma 2-28-22
//----------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Title: class VsiRouteAxiSlavePortalInterface: AXI slave portal interface to
//                                          the VSI Route
// ---------------------------------------------------------------------------
//
// The ~class VsiRouteAxiSlavePortalInterface~ is a TLM-2.0 compliant SystemC
// model that implements the VsiRoute portal interface of an AXI slave.
//
// This class inherits the common AXI objects and methods from the
// VsiRouteAxiCommonPortalInterface and consists mainly of a simple target socket
// and a simple initiator socket that should be connected to the TLM VTL AXI
// slave transactor and a flag that determines whether the portal should wait
// for rtos interrupts before sending packets to the RTL side or not.
//
// The callback function registered to its rxFrameSocket is responsible for
// converting the TLM generic payload to an VsiRoute AXI packet and redirecting it 
// to the VSI Route bus.
//----------------------------------------------------------------------------

class VsiRouteAxiSlavePortalInterface : public VsiRouteAxiCommonPortalInterface {

    SC_HAS_PROCESS(VsiRouteAxiSlavePortalInterface);

  public:
    tlm_utils::simple_target_socket<VsiRouteAxiSlavePortalInterface, 32> rxFrameSocket;
    tlm_utils::simple_initiator_socket<VsiRouteAxiSlavePortalInterface, 32> txConfigSocket;

  private:
    struct IvnNodeXProtocol AXISendMsg;

  public:
    //-------------------------------------------
    // Constructors/Destructors

    VsiRouteAxiSlavePortalInterface(
        sc_module_name name,
        int portId, uint8_t XProtocolCh );

    ~VsiRouteAxiSlavePortalInterface();

    // -------------------------------------------------------------
    // Topic: TLM-2.0 target required transport virtual function
    // -------------------------------------------------------------
    //
    // | ::b_transport_for_rx_frames()
    //
    // This is the TLM-2.0 compliant ~transport~ function required to be
    // registered with TLM-2.0 target socket, ~rxFrameSocket~.
    //
    // Specifically in this case it is the callback which redirects
    // the RX frames being broadcast to the PAVE360 backplane, to the
    // VsiRoute automotive bus.
    //---------------------------------------------------------

    // (begin inline source)

    void b_transport_for_rx_frames(
        tlm_generic_payload &trans, sc_time &/*delay*/ );

    // (end inline source)
};

#endif // _VsiRouteAxiSlavePortalInterface_h
