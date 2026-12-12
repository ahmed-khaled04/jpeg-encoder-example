//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiRouteAxiCommonPortalInterface_h
#define _VsiRouteAxiCommonPortalInterface_h

#include <sstream>
#include "unistd.h"
#include <map>

#include "systemc.h"
#include "svdpi.h"
#include "tlm.h"
#include "simple_target_socket.h"
#include "simple_initiator_socket.h"

#include "XlSyscTimeAdvancer.h"
#include "ConvertVpiSimTime.h"
#include "VadtTlmCanConfig.h"

#include "IvnNode.h"

#include "VsiTimeSync.h"
#include "VsiRouteBasePortalInterface.h"

#include "VtlTlmAxiSlaveConfig.h"
#include "VtlTlmAxiMasterConfig.h"

#include "VsiRouteAxiMapper.h"

#define IS_PRINT_DATA_ENABLED true

using std::string;

//______________________________________                      ________________
// class VsiRouteAxiCommonPortalInterface \____________________/ markma 2-17-22
//----------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Title: class VsiRouteAxiCommonPortalInterface: Common AXI portal interface used
//                                           in any AXI protocol port.
// ---------------------------------------------------------------------------
//
// The ~class VsiRouteAxiCommonPortalInterface~ is a TLM-2.0 compliant SystemC model
// that implements the basic and common methods of the AXI protocol
// (Master, Slave or irq)
//----------------------------------------------------------------------------


class VsiRouteAxiCommonPortalInterface : public VsiRouteBasePortalInterface {

    SC_HAS_PROCESS(VsiRouteAxiCommonPortalInterface);

  private:
    // Represents the channel number on which the AXI packets would be sent
    // or received on through the VSI-Route.
    // For AXI, it's set with a constant value DEFAULT_AXI_CHANNEL that's set
    // in VsiRouteDefs.h header file.
    static const unsigned char dChannelNumber = DEFAULT_AXI_CHANNEL;

    // Those flags are used to determine whether the child AXI portal is slave
    // or master or not.
    bool dIsSlave;
    bool dIsMaster;

    uint8_t dXProtocolCh;

  protected:
    // Queues for storing a pointer to AXI packets received from the VSI Route
    // bus, where a queue stores the AXI requests received on the AXI Master
    // portal, and another queue stores the AXI responses received on the AXI
    // Slave portal, and each queue is associated with a systemC event to
    // notify the waiting threads that a new AXI packet has been received.
    std::queue <struct IvnNodeXProtocol*> dMasterRequestQ;
    std::queue <struct IvnNodeXProtocol*> dReadResponseQ;

    sc_event dMasterRequestEvent;
    sc_event dReadResponseEvent;

    // This flag is used to determine whether the strobe value should be
    // appended to the AXI packet data array or not.
    bool dEnableStrobes;

    // Represents the ID of the AXI port in TLM side on which the AXI packets
    // would be sent or received.
    // It's set by each child AXI portal and passed to the constructor. 
    int dPortId;
    
  public:
    //-------------------------------------------
    // Constructors/Destructors

    VsiRouteAxiCommonPortalInterface( sc_module_name name, int portId, uint8_t XProtocolCh);
    ~VsiRouteAxiCommonPortalInterface();

    // Helper function for returning the AXI port ID to which the VSI-Route
    // would send AXI packets.
    int getPortId() { return dPortId; }

    // Helper function to enable or disable sending strobes with the AXI data
    void enableStrobes( bool enable );

  private:
    // The main thread that handles the received AXI packets and distribute to
    // the correct queue to be processed by the correct portal.
    void handleReceivedReqMethod();

  protected:
    // States whether the child AXI portal is slave or master or not.
    void setIsSlave( bool isSlave );
    void setIsMaster( bool isMaster );

    // Converts between AXI VsiRoute packet and AXI TLM packet
    void convertVsiRouteToTlm(
        IvnNodeXProtocol *AXIMsg,
        tlm::tlm_generic_payload *trans );
    void convertTlmToVsiRoute(
        IvnNodeXProtocol *AXIMsg,
        tlm::tlm_generic_payload *trans );

    // Dumps the AXI VsiRoute packet and AXI TLM packet on the terminal, along with
    // the message passed as an argument.
    void printPacketInfo(
        const char *functionName,
        const char *packetDirection,
        tlm_generic_payload *trans );

    void printPacketInfo(
        const char *functionName,
        const char *packetDirection,
        IvnNodeXProtocol *AXIMsg );
};

#endif // _VsiRouteAxiCommonPortalInterface_h
