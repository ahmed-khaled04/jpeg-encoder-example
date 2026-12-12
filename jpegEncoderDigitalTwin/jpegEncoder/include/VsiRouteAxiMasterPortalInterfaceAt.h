//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiRouteAxiMasterPortalInterfaceAt_h
#define _VsiRouteAxiMasterPortalInterfaceAt_h

#include "VsiRouteAxiCommonPortalInterface.h"

//______________________________________                      ________________
// class VsiRouteAxiMasterPortalInterfaceAt \____________________/ markma 2-17-22
//----------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Title: class VsiRouteAxiMasterPortalInterfaceAt: AXI master portal interface to
//                                           the VsiRoute automotive bus
// ---------------------------------------------------------------------------
//
// The ~class VsiRouteAxiMasterPortalInterfaceAt~ is a TLM-2.0 compliant SystemC model
// that implements the VsiRoute portal interface of an AXI master.
//
// This class inherits the common AXI objects and methods from the
// VsiRouteAxiCommonPortalInterface and consists mainly of a simple initiator socket
// that should be connected to the TLM VTL AXI master transactor and the channel
// number that would be used to exchange packets on with the VsiRoute automotive bus.
//
// A SC_THREAD is also defined to redirect AXI master packets from the VsiRoute bus
// to the TLM backplane and send back the received response to the VsiRoute bus.
//----------------------------------------------------------------------------

class VsiRouteAxiMasterPortalInterfaceAt : public VsiRouteAxiCommonPortalInterface {

    SC_HAS_PROCESS(VsiRouteAxiMasterPortalInterfaceAt);

  public:
    tlm_utils::simple_initiator_socket<VsiRouteAxiMasterPortalInterfaceAt, 32> txFrameSocket;

  private:
    unsigned char *dTransData;

  public:
    //-------------------------------------------
    // Constructors/Destructors

    VsiRouteAxiMasterPortalInterfaceAt(
        sc_module_name name,
        int portId, uint8_t XProtocolCh );

    ~VsiRouteAxiMasterPortalInterfaceAt();

  private:
    // -------------------------------------------------------------
    // ::handleMasterRequests()
    //
    // This is the main thread for receiving AXI Master packets from
    // the VsiRoute automotive bus on the specified channel and
    // redirecting these packets to the PAVE360 backplane, then
    // responding back with the received response.
    //---------------------------------------------------------
    void handleMasterRequests();

    //---------------------------------------------------------
    // ::masterNbTransportFw()
    //
    // This is a "convenience wrapper" around the master initiator socket's
    // ::nb_transport_fw() call that sets up phase, does error checking, etc.
    //---------------------------------------------------------

    void masterNbTransportFw(
        tlm_generic_payload &trans, tlm_phase phase, sc_time &delay );

    //---------------------------------------------------------
    // ::nb_transport_bw()
    //
    // These are required callbacks for a tlm_utlis::simple_initiator_socket().
    // In this case ::nb_transport_bw() for the 'txFrameSocket' TLM initiator
    // socket. And the DMI callback is not used at all.
    //
    // The DMI and DEBUG interfaces are not used at all. By not registering
    // the unused callback functions with a simple_initiator_socket(), the
    // default ones will be used which will give errors if called.
    //---------------------------------------------------------

    tlm_sync_enum nb_transport_bw(
        tlm_generic_payload &trans,
        tlm_phase &phase,
        sc_time &delay );

    void errorExpectedSidebandConfig( const char *functionName,
        int line, const char *file )
    {   char messageBuffer[1024];
        sprintf( messageBuffer,
            "In '%s' expected to see a sideband configuration extension "
            "attached to the TLM generic payload trans [line #%d of '%s'].\n",
            functionName, line, file );
        SC_REPORT_FATAL( "AXI-FATAL", messageBuffer ); }

};

#endif // _VsiRouteAxiMasterPortalInterfaceAt_h
