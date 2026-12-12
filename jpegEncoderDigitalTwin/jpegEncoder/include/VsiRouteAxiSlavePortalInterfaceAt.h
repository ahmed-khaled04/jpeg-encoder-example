//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiRouteAxiSlavePortalInterfaceAt_h
#define _VsiRouteAxiSlavePortalInterfaceAt_h

#include "VsiRouteAxiCommonPortalInterface.h"
#include "VtlTlmAxiSlaveConfig.h"

//_______________________________________                     ________________
// class VsiRouteAxiSlavePortalInterfaceAt \___________________/ markma 2-28-22
//----------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Title: class VsiRouteAxiSlavePortalInterfaceAt: AXI slave portal interface to
//                                               the VSI Route
// ---------------------------------------------------------------------------
//
// The ~class VsiRouteAxiSlavePortalInterfaceAt~ is a TLM-2.0 compliant SystemC
// model that implements the VsiRoute portal interface of an AXI slave.
//
// This class inherits the common AXI objects and methods from the
// VsiRouteAxiCommonPortalInterface and consists mainly of a simple target socket
// that should be connected to the TLM VTL AXI slave transactor and the channel
// number that would be used to exchange packets on with the VSI Route.
//
// The callback function registered to its rxFrameSocket is responsible for
// converting the TLM generic payload to an VsiRoute AXI packet and redirecting it 
// to the VSI Route bus.
//----------------------------------------------------------------------------

class VsiRouteAxiSlavePortalInterfaceAt : public VsiRouteAxiCommonPortalInterface {

    SC_HAS_PROCESS(VsiRouteAxiSlavePortalInterfaceAt);

  public:
    tlm_utils::simple_target_socket<VsiRouteAxiSlavePortalInterfaceAt, 32> rxFrameSocket;
    tlm_utils::simple_target_socket<VsiRouteAxiSlavePortalInterfaceAt, 32> rxFrameDataSocket;

    tlm_utils::simple_initiator_socket<VsiRouteAxiSlavePortalInterfaceAt, 32> txConfigSocket;

    struct IvnNodeXProtocol AXISendMsg;

  private:
    VtlTlmAxiSlaveConfig dSlaveDriverConfig;

    int dEnableResponseDelays;
    int dEnableReadyDelays;

    // Unbounded tlm_fifo's for queueing WRITE ADDR and DATA channel transactions.
    tlm::tlm_fifo<tlm_generic_payload *> dWriteAddrRequests;
    tlm::tlm_fifo<tlm_generic_payload *> dWriteDataRequests;

    sc_mutex dExecuteVsiRoutePacketMutex;

    std::queue <tlm_generic_payload*> dReusableGpQueue;
    std::queue <tlm_generic_payload*> dTransQ;

    sc_event dTransEvent;

  public:
    //-------------------------------------------
    // Constructors/Destructors

    VsiRouteAxiSlavePortalInterfaceAt(
        sc_module_name name,
        int portId, uint8_t XProtocolCh );

    ~VsiRouteAxiSlavePortalInterfaceAt();

    //---------------------------------------------------------
    // ::configure()
    //
    // Config function to program this slave's VTL AXI driver for
    // BLOCKING_LT_MODE, FOUR_PHASE_AT_MODE, or SIX_PHASE_AT_MODE,
    // depending on which TLM SlaveMemory model is being used.
    //---------------------------------------------------------

    void configure();

  private:
    //---------------------------------------------------------
    // ::mergeWriteAddrAndDataRequests()
    //---------------------------------------------------------

    void mergeWriteAddrAndDataRequests();

    //---------------------------------------------------------
    // ::handleSlaveWriteRequest()
    // ::handleReadResponse()
    //
    // Thread functions that get forked for each slave memory WRITE or READ
    // request from the VTL AXISlave transactor driver.
    //
    // Each forked thread is responsible for sending the response and
    // can choose to do so at any arbitrary delayed time thus demonstrating
    // out-of-order responses.
    //---------------------------------------------------------

    void handleSlaveWriteRequest( tlm_generic_payload *trans );
    void handleReadResponse( );

    //---------------------------------------------------------
    // ::nb_transport_fw()
    // ::nb_transport_fw_write_data()
    //
    // These are the required virtual functions for the simple_initiator_target
    // sockets. In this particular case ::nb_transport_fw() is the main
    // callback function for all incoming WRITE and READ TLM GP transactions
    // from the slave driver respectively.
    //---------------------------------------------------------

    tlm_sync_enum nb_transport_fw(
        tlm_generic_payload &trans, tlm_phase &phase, sc_time &delay );

    tlm_sync_enum nb_transport_fw_write_data(
        tlm_generic_payload &trans, tlm_phase &phase, sc_time &delay );

};

#endif // _VsiRouteAxiSlavePortalInterfaceAt_h
