//--------------------------------------------------------------------------//
// Siemens EDA                                                              //
// Unpublished work. (C) Copyright 2021 Siemens                             //
//                                                                          //
// This material contains trade secrets or otherwise confidential           //
// information owned by Siemens Industry Software Inc. or its affiliates    //
// (collectively, "SISW"), or its licensors. Access to and use of this      //
// information is strictly limited as set forth in the Customer's           //
// applicable agreements with SISW.                                         //
//                                                                          //
// This material (reprints of pages, PDFs, complete code examples) may not  //
// be copied, distributed, or otherwise disclosed outside of the Customer’s //
// facilities without the express written permission of SISW, and may not   //
// be used in any way not expressly authorized by SISW.                     //
//--------------------------------------------------------------------------//

#ifndef _VsiCanToEthAdasGateway_h
#define _VsiCanToEthAdasGateway_h

#include "systemc.h"
#include "svdpi.h"
#include "tlm.h"
#include "tlm_utils/simple_target_socket.h"
#include "tlm_utils/simple_initiator_socket.h"

#include "ConvertVpiSimTime.h"
#include "VadtTlmCanConfig.h"

#include "XlEtherPacketSnooper.h"

//___________________________                                  _______________
// class VsiCanToEthAdasGateway \_____________________________/ johnS 12-12-22
//
// This is a special implementation of a CAN-to-ethernet gateway that is
// taylored especially for ADAS control package exchanges between a CARLA
// vehicle scenario simulator client and a ROS based ADAS control module.
//
// The ROS ADAS control module communicates exclusively with individual CAN
// frames for each control parameter. It its RX direction it receives vehicle
// sensor data items (position, speed, orientation, etc) as individual CAN
// frames _from_ the CARLA client. In its TX direction it transmits vehicle
// actuator data items (steering, throttle, brake) _to_ the CARLA client.
//
// What is distinct about this CanToEthGateway is that there is not a one-to-one
// correspondence between individual CAN frames and ethernet frames as there is
// with the generic gateway (see class XlCanToEthGateway). Rather in this case
// groupings of individual CAN frames are aggregated into single ether frames
// for efficiency in the ROS -> CARLA (actuator) direction and conversely
// deaggregated from single ether frames to individual CAN frames in the
// CARLA -> ROS (sensor data) direction.
//----------------------------------------------------------------------------

class VsiCanToEthAdasGateway : public sc_module {
    SC_HAS_PROCESS(VsiCanToEthAdasGateway);

  public:
    // TLM sockets for the CAN-facing side of this gateway.
    tlm_utils::simple_initiator_socket<VsiCanToEthAdasGateway, 32> txCanSocket;
    tlm_utils::simple_target_socket<VsiCanToEthAdasGateway, 32> rxCanSocket;

    // TLM sockets for ethernet-facing side of this gateway.
    tlm_utils::simple_initiator_socket<VsiCanToEthAdasGateway, 32> txEtherSocket;
    tlm_utils::simple_target_socket<VsiCanToEthAdasGateway, 32> rxEtherSocket;

    // Analysis port to feed EthSnooper subscriber for verbose intelligent
    // dumping of IP packets on the ethernet-facing side of this gateway.
    tlm::tlm_analysis_port<tlm::tlm_generic_payload> analysisPort;

    // This 2nd ~analysis port~ is for hooking monitor subscribers into a
    // CAN packet monitor to allow snooping of the CAN-facing side of this
    // gateway.
    tlm::tlm_analysis_port<tlm::tlm_generic_payload> canMonitorPort;

  private:
    VadtTlmCanConfig dTxCanConfig;
    VadtTlmCanConfig dRxCanConfig;

    sc_event dGotArpReplyEvent; // Event notifying ARP reply has arrived.

    // This objects are for reusable TX operations (out of the ETH initiator
    // socket or the CAN intiator socket). Invariant fields are set up apriori
    // at init time for most efficiency.
    tlm::tlm_generic_payload dTxEthTrans;
    tlm::tlm_generic_payload dTxCanTrans;

    // Both of these packet objects are reusable among multiple transactions
    // for the best efficiency possible of not having to recreate them each
    // time.
    XlEtherPacketSnooper::EtherFrame *dReusableArpFrame;
    XlEtherPacketSnooper::EtherFrame *dReusableUdpFrame;

    // My own MAC and IP addresses
    unsigned char dMyMacAddress[XlEtherPacketSnooper::ETH_ADDR_NUM_BYTES];
    unsigned char dMyIpAddress[XlEtherPacketSnooper::IPV4_ADDR_NUM_BYTES];

    // MAC and IP addresses of peer gateway
    unsigned char dYourMacAddress[XlEtherPacketSnooper::ETH_ADDR_NUM_BYTES];
    unsigned char dYourIpAddress[XlEtherPacketSnooper::IPV4_ADDR_NUM_BYTES];

    bool dIsPeerMacAddrInitialized;

    tlm::tlm_fifo<XlEtherPacketSnooper::EtherFrame *> dCurrentTxFrameQueue;

    bool dIsCanMonitoringEnabled;

  public:
    //---------------------------------------------------------
    // Constructors/Destructors

    VsiCanToEthAdasGateway( sc_module_name name,
        unsigned char myMacAddress[],
        unsigned char myIpAddress[],
        unsigned char yourIpAddress[] );
    ~VsiCanToEthAdasGateway();

    void enableCanMonitoring( bool enable ) {
        dIsCanMonitoringEnabled = enable; }

  private:
    //---------------------------------------------------------
    // Service thread

    void serviceTxFrameQueueThread(); // This is a local SC_THREAD

    // -------------------------------------------------------------
    // Topic: TLM-2.0 target required transport virtual functions
    // -------------------------------------------------------------
    //
    // | ::nb_transport_***()
    //
    // This is the TLM-2.0 compliant ~transport~ function required to be
    // registered with TLM-2.0 target socket, ~rxCanSocket~ & ~rxEtherSocket~.
    //
    // It is the callback which processes RX frames being broadcast to the
    // CAN TLM bus and the Ethernet Switch.
    //---------------------------------------------------------

    // (begin inline source)

    tlm::tlm_sync_enum nb_transport_rx_can(
        tlm::tlm_generic_payload &trans,
        tlm::tlm_phase &phase, sc_time &delay );

    tlm::tlm_sync_enum nb_transport_rx_eth(
        tlm::tlm_generic_payload &trans,
        tlm::tlm_phase &phase, sc_time &delay );
    // (end inline source)

    //---------------------------------------------------------
    // Helper functions
    //---------------------------------------------------------

    void initializePeerMacAddr();

    void dumpEthernetPacket(
        unsigned packetTotalNumBytes,
            const XlEtherPacketSnooper::EtherPacket *packet );

    //---------------------------------------------------------
    // Accessor functions for setting packet fields
    //---------------------------------------------------------

  public:
    // This public accessor can be used for the case where the peer connection
    // is not equipped to handle ARP resolution packets. In this case by
    // setting up the peer MAC address explicitly, the caller can override the
    // automatic sending of an ARP packet to determine peer MAC address.
    void setPeerMacAddress( unsigned char peerMacAddress[] );

  private:
    void setSrcMacAddress( XlEtherPacketSnooper::EtherPacket *packet,
            unsigned char srcMacAddress[] ){
        memcpy( (char *)packet->srcAddr, (const char *)srcMacAddress,
            XlEtherPacketSnooper::ETH_ADDR_NUM_BYTES ); }

    void setSrcIpAddress( XlEtherPacketSnooper::EtherPacket *packet,
            unsigned char srcIpAddress[] ){
        XlEtherPacketSnooper::Ipv4Packet *ipv4Packet
            = (XlEtherPacketSnooper::Ipv4Packet *)packet->payload;
        memcpy( (char *)ipv4Packet->srcAddr, (const char *)srcIpAddress, 
            XlEtherPacketSnooper::IPV4_ADDR_NUM_BYTES ); }

    void setDestMacAddress(
            XlEtherPacketSnooper::EtherPacket *packet,
            unsigned char destMacAddress[] ){
        memcpy( (char *)packet->destAddr, (const char *)destMacAddress,
            XlEtherPacketSnooper::ETH_ADDR_NUM_BYTES ); }

    void setDestIpAddress( XlEtherPacketSnooper::EtherPacket *packet,
            unsigned char destIpAddress[] ) {
        XlEtherPacketSnooper::Ipv4Packet *ipv4Packet
            = (XlEtherPacketSnooper::Ipv4Packet *)packet->payload;
        memcpy( (char *)ipv4Packet->destAddr, (const char *)destIpAddress,
            XlEtherPacketSnooper::IPV4_ADDR_NUM_BYTES ); }

    void setArpKind( bool isRequest ){
        XlEtherPacketSnooper::EtherPacket *packet
            = const_cast<XlEtherPacketSnooper::EtherPacket *>(
                dReusableArpFrame->packet() );
        XlEtherPacketSnooper::ArpPacket *arpPacket
            = (XlEtherPacketSnooper::ArpPacket *)packet->payload;

        arpPacket->operation = htons( isRequest==true?1:2 );

        if( isRequest == false ){ // i.e. if 'isReply' ...
            // Color in dest MAC address, and target hardware address with
            // "dYourMacAddress".
            setDestMacAddress( packet, dYourMacAddress );
            memcpy( arpPacket->tha, dYourMacAddress,
                XlEtherPacketSnooper::ETH_ADDR_NUM_BYTES );
        }
    }

    void setHeaderChecksum( XlEtherPacketSnooper::EtherPacket *packet,
            unsigned short checksum ) {
        XlEtherPacketSnooper::Ipv4Packet *ipv4Packet
            = (XlEtherPacketSnooper::Ipv4Packet *)packet->payload;
        ipv4Packet->headerChecksum = htons(checksum); }

    void setupArpPacket();
    void setupUdpPacket();

    void calculateIpv4HeaderChecksum(
        XlEtherPacketSnooper::EtherPacket *packet );

    //---------------------------------------------------------
    // Main packet transmission functions
    //---------------------------------------------------------

    void sendEtherTrans( XlEtherPacketSnooper::EtherFrame *txEthFrame );
    void sendCanTrans();
    void queueTxFrame( XlEtherPacketSnooper::EtherFrame *txEthFrame ){
        dCurrentTxFrameQueue.nb_put( txEthFrame ); }

    //---------------------------------------------------------
    // Error Handlers
    //---------------------------------------------------------

    void errorOnTransport( const char *functionName,
        int line, const char *file )
    {   char messageBuffer[1024];
        sprintf( messageBuffer,
            "%s: Error on transport socket '%s' [line #%d of '%s'].\n",
            functionName, txEtherSocket.name(), line, file );
        SC_REPORT_FATAL( "ETH-FATAL", messageBuffer ); }

    void errorOnTransportPhase( const char *functionName,
        tlm::tlm_phase expectedPhase,
        tlm::tlm_phase actualPhase,
        int line, const char *file )
    {   char messageBuffer[1024];
        const char *expectedPhaseStr;
        const char *actualPhaseStr;
        switch( expectedPhase ){
            case tlm::UNINITIALIZED_PHASE:
                expectedPhaseStr = "tlm::UNINITIALIZED_PHASE"; break;
            case tlm::BEGIN_REQ:  expectedPhaseStr = "tlm::BEGIN_REQ";  break;
            case tlm::END_REQ:    expectedPhaseStr = "tlm::END_REQ";    break;
            case tlm::BEGIN_RESP: expectedPhaseStr = "tlm::BEGIN_RESP"; break;
            case tlm::END_RESP:   expectedPhaseStr = "tlm::END_RESP";   break;
            default: expectedPhaseStr = "tlm::UNINITIALIZED_PHASE"; break;
        }
        switch( actualPhase ){
            case tlm::UNINITIALIZED_PHASE:
                actualPhaseStr = "tlm::UNINITIALIZED_PHASE"; break;
            case tlm::BEGIN_REQ:  actualPhaseStr = "tlm::BEGIN_REQ";  break;
            case tlm::END_REQ:    actualPhaseStr = "tlm::END_REQ";    break;
            case tlm::BEGIN_RESP: actualPhaseStr = "tlm::BEGIN_RESP"; break;
            case tlm::END_RESP:   actualPhaseStr = "tlm::END_RESP";   break;
            default: actualPhaseStr = "tlm::UNINITIALIZED_PHASE"; break;
        }
        sprintf( messageBuffer,
            "%s: '%s' phase error on transport socket '%s' "
            "expectedPhase=%s actualPhase=%s [line #%d of '%s'].\n",
            name(), txEtherSocket.name(), functionName,
            expectedPhaseStr, actualPhaseStr, line, file );
        SC_REPORT_FATAL( "ETH-FATAL", messageBuffer ); }

    void errorUnexpectedRxPacket( const char *functionName )
    {   char messageBuffer[1024];
        sprintf( messageBuffer,
            "%s: Received an unexpected RX packet at a time when the "
            "'expected RX packet' queue was empty.",
            functionName );
        SC_REPORT_FATAL( "ETH-FATAL", messageBuffer ); }
};
#endif // _VsiCanToEthAdasGateway_h
