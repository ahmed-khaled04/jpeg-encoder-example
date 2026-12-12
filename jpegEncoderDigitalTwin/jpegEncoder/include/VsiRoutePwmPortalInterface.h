//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2025 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiRoutePwmPortalInterface_h
#define _VsiRoutePwmPortalInterface_h

#include <sstream>
#include "unistd.h"

#include "systemc.h"
#include "svdpi.h"
#include "tlm.h"
#include "simple_target_socket.h"
#include "simple_initiator_socket.h"

#include "ConvertVpiSimTime.h"

#include "XlPwmConfig.h"

#include "VsiRouteBasePortalInterface.h"

using std::string;

//_____________________________                               _______________
// class VsiRoutePwmPortalInterface \_____________________________/ markma 7-30-25
//----------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Title: class VsiRoutePwmPortalInterface: PWM portal interface to VsiRoute automotive bus
// ---------------------------------------------------------------------------
//
// The ~class VsiRoutePwmPortalInterface~ is a TLM-2.0 compliant SystemC model that
// implements a PWM portal interface used to connect the PAVE360 backplane to
// the VsiRoute automotive bus by openning a TLM initiator/target sockets between the
// portal and the PAVE360 backplane from one side, and from the other side it
// initializes the connection with the VsiRoute automotive bus by calling special
// APIs provided by the VsiRoute automotive bus header files. After that, the portal
// would be responsible to redirect any PWM packet found on the PAVE360 backplane
// to the VsiRoute automotive bus and vice versa.
//
// To handle the synchronization between the PAVE360 backplane and the VsiRoute
// automotive bus, a sync packet is sent periodically with every rtosInterrupt
// call to the VsiRoute automotive bus to update the bus with the current simulation
// time of the PAVE360 backplane.

// -------------------------------------------------------------
// Topic: VsiRoutePwmPortalInterface TLM-2.0 PWM TLM bus interface sockets
// -------------------------------------------------------------
//
// The 2 sockets that are connected out to the TLM PWM bus use standard TLM-2.0
// ~class simple_target_socket~ and ~class simple_initiator_socket~
// _convenience sockets_ as follows,
//
// | simple_initiator_socket<VsiRoutePwmPortalInterface, 32> txFrameSocket;
// | simple_target_socket<VsiRoutePwmPortalInterface, 32> rxFrameSocket;
//
// Each socket and its purpose is described here,
//
// - *txFrameSocket* - Initiator used to non-blockingly (fire and forget) or
//   blockingly send TX _put data frames_ out to the TLM PWM bus and over to
//   the PWM bridge so as to broadcast PWM frames to the RTL PWM bus facing
//   side of the bridge.
//
// - *rxFrameSocket* - Target socket that receives and processes RX _get data
//   frames_ and _get remote frames_ when they are broadcast to PWM TLM bus.
//   In this design these originate from the RTL PWM bus facing side of the
//   PWM bridge to/from the RTL side.
//----------------------------------------------------------------------------

class VsiRoutePwmPortalInterface : public VsiRouteBasePortalInterface {

    SC_HAS_PROCESS(VsiRoutePwmPortalInterface);

  public:
    // These are the 2 independent public TLM-2.0 sockets to which testbench
    // components can bind to this driver.
    //
    // See description in comments above for the usage of these sockets.

    tlm_utils::simple_initiator_socket<VsiRoutePwmPortalInterface, 32> txFrameSocket;
    tlm_utils::simple_target_socket<VsiRoutePwmPortalInterface, 32> rxFrameSocket;

  private:
    // -------------------------------------------------------------
    // Topic: Configuration objects and TLM generic payload container
    // -------------------------------------------------------------
    //
    // These are the local PWM config objects and TLM generic payload
    // (~trans~) object to be reused for all PWM frame transactions. Declaring
    // them as members has the advantage of only having to set them up once at
    // init time then reusing them for the entire simulation - thus minimizing
    // overhead.

    // (begin inline source)

    XlPwmConfig dTxPwmConfig;
    tlm::tlm_generic_payload dTxTrans;

    struct IvnNodeXProtocol PWMSendMsg;

    // Represents the channel number on which the PWM packets would be sent
    // or received on through the VSI-Route. it's set dynamically via constructor parameter.
    uint8_t dXProtocolCh;

    uint8_t dConnectionId;

    bool dIsFireAndForget;

    // (end inline source)

  public:
    //-------------------------------------------
    // Constructors/Destructors

    VsiRoutePwmPortalInterface(
        sc_module_name name,
        uint8_t connectionId,
        uint8_t XProtocolCh );

    ~VsiRoutePwmPortalInterface();

    void enableFireAndForget( bool enable ) { dIsFireAndForget = enable; }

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
    // VsiRoute automotive bus.
    //---------------------------------------------------------

    // (begin inline source)

    tlm::tlm_sync_enum nb_transport_fw(
        tlm::tlm_generic_payload &trans,
        tlm::tlm_phase &phase, sc_time &delay );

    // (end inline source)

    void b_transport(
        tlm_generic_payload &trans, sc_time &delay);

    void handleNbRequestsThread( tlm_generic_payload *trans );

    // -------------------------------------------------------------
    // ::MainThread()
    //
    // Main thread for initializing the connection with the VsiRoute
    // automotive bus, blockingly receiving PWM packets from the
    // VsiRoute automotive bus, and redirecting these packets to the
    // PAVE360 backplane.
    //---------------------------------------------------------

    void mainThread();

  private:
    void convertVsiRouteToTlm(
        IvnNodeXProtocol *pwmMsg ,
        tlm::tlm_generic_payload *trans );

    void convertTlmToVsiRoute(
        IvnNodeXProtocol *pwmMsg ,
        tlm::tlm_generic_payload *trans );

    void printPacketInfo(
        const char *functionName,
        const char *packetDirection,
        IvnNodeXProtocol *pwmMsg  );

    void printPacketInfo(
        const char *functionName,
        const char *packetDirection,
        tlm_generic_payload *trans );

};

#endif // _VsiRoutePwmPortalInterface_h
