//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2024 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiRouteCanFdPortalInterface_h
#define _VsiRouteCanFdPortalInterface_h

#include <sstream>
#include "unistd.h"

#include "systemc.h"
#include "svdpi.h"
#include "tlm.h"
#include "simple_target_socket.h"
#include "simple_initiator_socket.h"

#include "ConvertVpiSimTime.h"
#include "VtlTlmCanFdConfig.h"

#include "VsiRouteBasePortalInterface.h"

#include "IvnNode.h"

using std::string;

//__________________________________
// class VsiRouteCanFdPortalInterface \_________________________________________
//----------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Title: class VsiRouteCanFdPortalInterface: CAN-FD portal interface to VSI Route
// ---------------------------------------------------------------------------
//
// The ~class VsiRouteCanFdPortalInterface~ is a TLM-2.0 compliant SystemC model that
// implements a CAN-FD portal interface used to connect the PAVE360 backplane to
// the VSI Route 
// by opening a TLM initiator/target sockets between the
// portal and the PAVE360 backplane from one side, and from the other side it
// initializes the connection with the VSI Route by calling special
// APIs provided by the VSI Route header files. After that, the portal
// would be responsible to redirect any CAN-FD packet found on the PAVE360 backplane
// to the VSI Route and vice versa.
//
// To handle the synchronization between the PAVE360 backplane and the S2S
// automotive bus, a sync packet is sent periodically with every rtosInterrupt
// call to the VSI Route to update the bus with the current simulation
// time of the PAVE360 backplane.

// -------------------------------------------------------------
// Topic: VsiRouteCanFdPortalInterface TLM-2.0 CAN-FD TLM bus interface sockets
// -------------------------------------------------------------
//
// The 2 sockets that are connected out to the TLM CAN-FD bus use standard TLM-2.0
// ~class simple_target_socket~ and ~class simple_initiator_socket~
// _convenience sockets_ as follows,
//
// | simple_initiator_socket<VsiRouteCanFdPortalInterface, 32> txFrameSocket;
// | simple_target_socket<VsiRouteCanFdPortalInterface, 32> rxFrameSocket;
//
// Each socket and its purpose is described here,
//
// - *txFrameSocket* - Initiator used to non-blockingly (fire and forget) or
//   blockingly send TX _put data frames_ out to the TLM CAN-FD bus and over to
//   the CAN-FD bridge so as to broadcast CAN-FD frames to the RTL CAN-FD bus facing
//   side of the bridge.
//
// - *rxFrameSocket* - Target socket that receives and processes RX _get data
//   frames_ and _get remote frames_ when they are broadcast to CAN-FD TLM bus.
//   In this design these originate from the RTL CAN-FD bus facing side of the
//   CAN-FD bridge to/from the RTL side.
//----------------------------------------------------------------------------
class VsiRouteCanFdPortalInterface : public VsiRouteBasePortalInterface {

    SC_HAS_PROCESS(VsiRouteCanFdPortalInterface);

  public:
    // These are the 2 independent public TLM-2.0 sockets to which testbench
    // components can bind to this driver.
    //
    // See description in comments above for the usage of these sockets.

    tlm_utils::simple_initiator_socket<VsiRouteCanFdPortalInterface, 32> txFrameSocket;
    tlm_utils::simple_target_socket<VsiRouteCanFdPortalInterface, 32> rxFrameSocket;

    struct IvnNodeCan CANSendMsg;

  private:
    // -------------------------------------------------------------
    // Topic: Configuration objects and TLM generic payload container
    // -------------------------------------------------------------
    //
    // These are the local CAN config objects and TLM generic payload
    // (~trans~) object to be reused for all CAN frame transactions. Declaring
    // them as members has the advantage of only having to set them up once at
    // init time then reusing them for the entire simulation - thus minimizing
    // overhead.

    // (begin inline source)

    tlm::tlm_generic_payload dTxTrans;

    VtlTlmCanFdConfig *dVtlTlmCanFdConfig;

    unsigned char dChannelNumber;

    // (end inline source)

  public:
    //-------------------------------------------
    // Constructors/Destructors

    VsiRouteCanFdPortalInterface(
        sc_module_name name,
        unsigned char channelNumber );

    ~VsiRouteCanFdPortalInterface();

    // -------------------------------------------------------------
    // Topic: TLM-2.0 target required transport virtual function
    // -------------------------------------------------------------
    //
    // | ::nb_transport_fw()
    //
    // This is the TLM-2.0 compliant ~transport~ function required to be
    // registered with TLM-2.0 target socket, ~rxFrameSocket~.
    //
    // Specifically in this case it is the callback which redirects
    // the RX frames being broadcast to the PAVE360 backplane, to the
    // VSI Route.
    //---------------------------------------------------------

    // (begin inline source)

    tlm::tlm_sync_enum nb_transport_fw_for_rx_frames(
        tlm::tlm_generic_payload &trans,
        tlm::tlm_phase &phase, sc_time &delay );

    // (end inline source)

    void b_transport_fw_for_rx_frames(
        tlm_generic_payload &trans, sc_time &delay);

    // -------------------------------------------------------------
    // ::canfdMainThread()
    //
    // Main thread for initializing the connection with the S2S
    // automotive bus, blockingly receiving CAN packets from the
    // VSI Route, and redirecting these packets to the
    // PAVE360 backplane.
    //---------------------------------------------------------

    void canfdMainThread();

  private:
    void convertVsiRouteToTlm(
        IvnNodeCan *CANMsg,
        tlm::tlm_generic_payload *trans );

    void convertTlmToVsiRoute(
        IvnNodeCan *CANMsg,
        tlm::tlm_generic_payload *trans );

    void printPacketInfo(
        const char *functionName,
        const char *packetDirection,
        IvnNodeCan *CANMsg );

    void printPacketInfo(
        const char *functionName,
        const char *packetDirection,
        tlm_generic_payload *trans );

};

#endif // _VsiRouteCanFdPortalInterface_h
