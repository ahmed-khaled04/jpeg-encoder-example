//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2025 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiRouteLinPortalInterface_h
#define _VsiRouteLinPortalInterface_h

#include <sstream>
#include <map>
#include "unistd.h"

#include "systemc.h"
#include "svdpi.h"
#include "tlm.h"
#include "simple_target_socket.h"
#include "simple_initiator_socket.h"

#include "ConvertVpiSimTime.h"

#include "VsiRouteBasePortalInterface.h"
#include "VtlTlmLinMasterConfig.h"
#include "VtlTlmLinSlaveConfig.h"

#include "IvnNode.h"
#include "VtlTlmLinCommon.h"

#define CHECKSUM_SIZE 1

using std::string;

//__________________________________
// class VsiRouteLinPortalInterface \_________________________________________
//----------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Title: class VsiRouteLinPortalInterface: LIN portal interface to VSI Route
// ---------------------------------------------------------------------------
//
// The ~class VsiRouteLinPortalInterface~ is a TLM-2.0 compliant SystemC model that
// implements a LIN portal interface used to connect the PAVE360 backplane to
// the VSI Route 
// by opening a TLM initiator/target sockets between the
// portal and the PAVE360 backplane from one side, and from the other side it
// initializes the connection with the VSI Route by calling special
// APIs provided by the VSI Route header files. After that, the portal
// would be responsible to redirect any LIN packet found on the PAVE360 backplane
// to the VSI Route and vice versa.
//
// To handle the synchronization between the PAVE360 backplane and the S2S
// automotive bus, a sync packet is sent periodically with every rtosInterrupt
// call to the VSI Route to update the bus with the current simulation
// time of the PAVE360 backplane.

// -------------------------------------------------------------
// Topic: VsiRouteLinPortalInterface TLM-2.0 LIN TLM bus interface sockets
// -------------------------------------------------------------
//
// The 2 sockets that are connected out to the TLM LIN bus use standard TLM-2.0
// ~class simple_target_socket~ and ~class simple_initiator_socket~
// _convenience sockets_ as follows,
//
// | simple_initiator_socket<VsiRouteLinPortalInterface, 32> txFrameSocket;
// | simple_target_socket<VsiRouteLinPortalInterface, 32> rxFrameSocket;
//
// Each socket and its purpose is described here,
//
// - *txFrameSocket* - Initiator used to non-blockingly (fire and forget) or
//   blockingly send TX _put data frames_ out to the TLM LIN bus and over to
//   the LIN bridge so as to broadcast LIN frames to the RTL LIN bus facing
//   side of the bridge.
//
// - *rxFrameSocket* - Target socket that receives and processes RX _get data
//   frames_ and _get remote frames_ when they are broadcast to LIN TLM bus.
//   In this design these originate from the RTL LIN bus facing side of the
//   LIN bridge to/from the RTL side.
//----------------------------------------------------------------------------
class VsiRouteLinPortalInterface : public VsiRouteBasePortalInterface {

    SC_HAS_PROCESS(VsiRouteLinPortalInterface);

  public:
    // These are the 2 independent public TLM-2.0 sockets to which testbench
    // components lin bind to this driver.
    //
    // See description in comments above for the usage of these sockets.

    tlm_utils::simple_initiator_socket<VsiRouteLinPortalInterface, 32> txFrameSocket;
    tlm_utils::simple_target_socket<VsiRouteLinPortalInterface, 32> rxFrameSocket;

    struct IvnNodeLin LINSendMsg;

  private:
    // -------------------------------------------------------------
    // Topic: Configuration objects and TLM generic payload container
    // -------------------------------------------------------------
    //
    // These are the local LIN config objects and TLM generic payload
    // (~trans~) object to be reused for all LIN frame transactions. Declaring
    // them as members has the advantage of only having to set them up once at
    // init time then reusing them for the entire simulation - thus minimizing
    // overhead.

    // (begin inline source)

    tlm::tlm_generic_payload dTxTrans;
    VtlTlmLinMasterConfig* dLinConfig;
    VtlTlmLinSlaveConfig* dLinSlaveConfig;
    char* dLinConfigFilePath;

    unsigned char dChannelNumber;
    std::map<int, int> dFrameIdToFrameTimeMap; // Define a map with two integers

    // (end inline source)

  public:
    //-------------------------------------------
    // Constructors/Destructors

    VsiRouteLinPortalInterface(
        sc_module_name name,
        unsigned char channelNumber,
        char* linFramesConfigPath = NULL );

    ~VsiRouteLinPortalInterface();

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
    // ::linMainThread()
    //
    // Main thread for initializing the connection with the S2S
    // automotive bus, blockingly receiving LIN packets from the
    // VSI Route, and redirecting these packets to the
    // PAVE360 backplane.
    //---------------------------------------------------------

    void linMainThread();

  private:
    void convertVsiRouteToTlm(
        IvnNodeLin *LINMsg,
        tlm::tlm_generic_payload *trans );

    void convertTlmToVsiRoute(
        IvnNodeLin *LINMsg,
        tlm::tlm_generic_payload *trans );

    void printPacketInfo(
        const char *functionName,
        const char *packetDirection,
        IvnNodeLin *LINMsg );

    void printPacketInfo(
        const char *functionName,
        const char *packetDirection,
        tlm_generic_payload *trans );
    
    void readLinFramesConfigurations();

};

#endif // _VsiRouteLinPortalInterface_h
