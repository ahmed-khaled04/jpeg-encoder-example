//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiEthGateway_h
#define _VsiEthGateway_h

#ifdef VSI_SYSTEM_C_CLIENT

#include "systemc.h"
#include "simple_target_socket.h"
#include "simple_initiator_socket.h"
#else
#define VSI_RAWC_TLM

#include "RawcTlmApi.h"
#include "RawcTlmApiThreaded.h"
#include "ConvertVpiSimTime.h"
using namespace RawcTlmApi;
namespace RawcTlmApi 
{
    class RawcTlmApiThreaded;
    class RawcTlmInitiatorSocket;
    class RawcTlmTargetSocket;
};
#endif

#include "svdpi.h"
#include "tlm.h"

#include "VsiTlmCommon.h"

#include "XlEtherPacketSnooper.h"

typedef void (*VsiEthGatewayRxCallbackType)(
    unsigned char *payload, unsigned numBytes, void *context );

//_____________________                                         ______________
// class VsiEthGateway \_______________________________________/ johnS 11-1-24
//----------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Title: class VsiEthGateway: Ethernet gateway network interface device
// ---------------------------------------------------------------------------
//
// The ~class VsiEthGateway~ is used to connect clients to other peers using
// raw Ethernet protocol. This gateway can be used with SystemC TLM clients and
// raw C/C++ TLM clients.
//
// You can think of this class as a reusable raw NIC (network interface card)
// device model similar to what you might have as a NIC adapter in a real
// computer. This class can serve as the underlying ethernet device that
// supports higher level APIs such as the POSIX socket programming API (see
// ~/usr/include/sys/socket.h~).
//
// This class has its own API that can be directly accessed by applications to
// gain low level access to Ethernet frame communications with the TLM fabric
// Ethernet protocol interconnect. But it also dovetails underneath another
// ~facade class VsiEthGatewayApi~ which itself presents a POSIX compliant
// higher level user-facing socket API. See the documentation of that class for
// more information.
//
// The ~class VsiEthGateway~ contains 2 TLM compliant TLM sockets,
//
// - *txFrameSocket* for TX _egress_ traffic out of the gateway to the TLM
//   fabric interconnect
// - *rxFrameSocket* for RX _ingress_ traffic into the gateway from the TLM
//   fabric interconnect
//
// The following text has more details about the API functions that this class
// supports.

class VsiEthGateway
#ifdef VSI_SYSTEM_C_CLIENT
: public sc_module 
#endif
{
  public:
#ifdef VSI_SYSTEM_C_CLIENT
    SC_HAS_PROCESS(VsiEthGateway);
    // TLM sockets for Ethernet interface, to be connected to TLM Ethernet switch
    tlm_utils::simple_initiator_socket<VsiEthGateway, 32> txFrameSocket;
    tlm_utils::simple_target_socket<VsiEthGateway, 32> rxFrameSocket;
#else
    // TLM sockets for Ethernet interface, to be connected to TLM Ethernet switch
    RawcTlmApi::RawcTlmInitiatorSocket *txFrameSocket;
    RawcTlmApi::RawcTlmTargetSocket *rxFrameSocket;
#endif
  private:
    // This object is for reusable TX operations (out of the ETH initiator
    // socket). Invariant fields are set up apriori at init time for most
    // efficiency.
    tlm_generic_payload dTxEthTrans;

    // This UDP/IP packet object is reusable among multiple transactions for
    // the best efficiency possible of not having to recreate it each time.
    XlEtherPacketSnooper::EtherFrame *dReusableArpFrame;
    XlEtherPacketSnooper::EtherFrame *dReusableUdpFrame;

    // My own MAC and IP addresses
    unsigned char dMyMacAddress[XlEtherPacketSnooper::ETH_ADDR_NUM_BYTES];
    unsigned char dMyIpAddress[XlEtherPacketSnooper::IPV4_ADDR_NUM_BYTES];

    // Your (peer's) MAC and IP addresses
    unsigned char dYourMacAddress[XlEtherPacketSnooper::ETH_ADDR_NUM_BYTES];
    unsigned char dYourIpAddress[XlEtherPacketSnooper::IPV4_ADDR_NUM_BYTES];

    VsiEthGatewayRxCallbackType dRecvEthernetPacket;
    void *dRecvEthernetPacketContext;

    // Thread method used to send queued ARP replies to received ARP requests.
    void sendArpReplyThread();
#ifdef VSI_SYSTEM_C_CLIENT
    sc_event dGotArpReplyEvent;
    sc_event dSendArpReplyEvent;
#else
    RawcTlmApi::RawcTlmApiThreaded *dSession;
    pthread_mutex_t dSendFrameMutex;
    bool dGotArpReplyFlag;
    bool dSendArpReplyFlag;

    // Standalone context wrapper for above thread method.
    static void *sendArpReplyThreadWrapper( void *context );
#endif
    bool dIsPeerAddrInitialized;
  public:
    //---------------------------------------------------------
    // Method: ::VsiEthGateway() constructor/destructor
    //
    // This is the constructor for either a ~SystemC TLM~ based VsiEthGateway
    // or a ~rawC TLM~ based one.
    //---------------------------------------------------------

    // (begin inline source)
    VsiEthGateway(
#ifdef VSI_SYSTEM_C_CLIENT
        sc_module_name name,
            // The SystemC module name.
#else
        RawcTlmApi::RawcTlmApiThreaded *session,
            // The handle of the connection of raw C/C++ clients with the
            // TLM FabricServer.
#endif
        const char *txConduitId,
            // TLM conduit ID that is used for the TX egress direction to the
            // TLM fabric interconnect.
        const char *rxConduitId,
            // TLM conduit ID that is used for the RX ingress direction from
            // the TLM fabric interconnect.
        unsigned char myMacAddress[],
            // The MAC address of the gateway where every character represents
            // one byte of the MAC address.
        unsigned char myIpAddress[] );
            // The IP address of the gateway where every character represents
            // one byte of the IP address.

    ~VsiEthGateway(); // Destructor
    // (end inline source)

    void transportFw( tlm_generic_payload &trans, tlm_phase &phase );

    //---------------------------------------------------------
    // Accessors

    //---------------------------------------------------------
    // Method: ::setDestinationIp()
    //
    // Set destination IP address to which subseuqent calls to *::sendPacket()*
    // will go. This will automatically trigger an ARP request to go out to
    // resolve the IP address to an associated MAC address.
    //
    // NOTE ! This call can result in blocking the caller (i.e. b_transport()
    // semantics) for some non-zero amount of simulated time. This is because
    // it will not return until the ARP reply containing the destination MAC
    // address is received. Please model your application to allow for this.
    //---------------------------------------------------------

    // (begin inline source)
    void setDestinationIp(
        const unsigned char *yourIpAddress );
            // Destination IP address where every character represents one byte
            // in the IP address.
    // (end inline source)

    //---------------------------------------------------------
    // Method: ::getMyIpAddr(), ::getYourIpAddr()
    //
    // Return this gateway device's assigned IP address and default
    // destination address respectively.

    // (begin inline source)
    const unsigned char *getMyIpAddr() const { return dMyIpAddress; }
    const unsigned char *getYourIpAddr() const { return dYourIpAddress; }
    // (end inline source)

  private:
    //---------------------------------------------------------
    // Helper functions for setting packet fields
    //---------------------------------------------------------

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
            memcpy( arpPacket->tpa, dYourIpAddress,
                XlEtherPacketSnooper::IPV4_ADDR_NUM_BYTES );
        }
    }

    void setArpTpa( const unsigned char *yourIpAddress ){
        XlEtherPacketSnooper::EtherPacket *packet
            = const_cast<XlEtherPacketSnooper::EtherPacket *>(
                dReusableArpFrame->packet() );
        XlEtherPacketSnooper::ArpPacket *arpPacket
            = (XlEtherPacketSnooper::ArpPacket *)packet->payload;

        // Color in Target IP address (for which we want to learn it's MAC
        // address if this is a request.
        memcpy( arpPacket->tpa, yourIpAddress,
            XlEtherPacketSnooper::IPV4_ADDR_NUM_BYTES );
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

    void sendEtherTrans( XlEtherPacketSnooper::EtherFrame *txEthFrame );

    //---------------------------------------------------------
    // ::formUdpPacket()
    //
    // Color the dReusableUdpFrame object with the contents of the given
    // payload and return a pointer to it.
    //
    // NOTE: Here we simply reuse the same UDP frame object over and over, but
    // only modifying the payload each time. This avoids heap fragmentation and
    // also minimizes overhead to improve overall performance.
    //---------------------------------------------------------

    XlEtherPacketSnooper::EtherFrame *formUdpPacket(
        unsigned char *payload, unsigned numBytes,
        unsigned char destMacAddress[XlEtherPacketSnooper::ETH_ADDR_NUM_BYTES],
        unsigned char destIpAddress[XlEtherPacketSnooper::IPV4_ADDR_NUM_BYTES] )
    {
        XlEtherPacketSnooper::EtherPacket *packet = 
            (XlEtherPacketSnooper::EtherPacket *) dReusableUdpFrame->packet();
        
        setDestMacAddress( packet, destMacAddress);
        setDestIpAddress ( packet, destIpAddress );
        
        // Set up UDP frame to send embedded payload frame using our reusable
        // UDP frame container object ...
        XlEtherPacketSnooper::Ipv4Packet *ipv4Packet =
            (XlEtherPacketSnooper::Ipv4Packet *)
                dReusableUdpFrame->packet()->payload;
        XlEtherPacketSnooper::UdpPacket *udpPacket =
            (XlEtherPacketSnooper::UdpPacket *)
                ipv4Packet->payload;

        // Simply transfer given payload contents into the reusable UDP frame
        // container ...
        memcpy( udpPacket->payload, payload, numBytes );

        unsigned udpPayloadLength = numBytes + 4*sizeof(unsigned short);

        udpPacket->length = htons( udpPayloadLength ),

        // IPV4 totalLength is minimum of 20 bytes IPV4 header + the UDP part.
        ipv4Packet->totalLength = htons( 20 + udpPayloadLength );

        // Now recompute total packet length.
        dReusableUdpFrame->recomputePacketTotalNumBytes();

        calculateIpv4HeaderChecksum( packet );

        return dReusableUdpFrame;
    }

#ifdef VSI_SYSTEM_C_CLIENT 
    void rxFrameBTransport(
    tlm::tlm_generic_payload &trans, 
    sc_time &delay );

    tlm::tlm_sync_enum rxFrameNbTransportFw(
    tlm::tlm_generic_payload &trans,
        tlm::tlm_phase &phase, sc_time &delay );   
#endif

  public:
    //---------------------------------------------------------
    // Main packet send/receive functions
    //---------------------------------------------------------

    //---------------------------------------------------------
    // Method: ::sendEthernetPacket()
    //
    // This method is used for sending Ethernet packets to other clients in the
    // system.
    //---------------------------------------------------------

    // (begin inline source)
    void sendEthernetPacket(
        unsigned char *payload, // The payload of the packet to be sent
        unsigned numBytes,      // Number of bytes in the payload
        unsigned char destMacAddress[XlEtherPacketSnooper::ETH_ADDR_NUM_BYTES],
            // Destination MAC address where every character represents one
            // byte in the MAC address.
        unsigned char destIpAddress[XlEtherPacketSnooper::IPV4_ADDR_NUM_BYTES]
            // Destination IP address where every character represents one byte
            // in the IP address.
    );
    // (end inline source)

    //---------------------------------------------------------
    // Method: ::sendPacket()
    //
    // This method is used for sending Ethernet packets to other clients in the
    // system. This variation assumes destination IP address is already been
    // set by calling *::setDestinationIp()*. In this case destination MAC
    // address will be determined using an ARP transaction and cached locally
    // if it is the first time for this particular destination.
    //---------------------------------------------------------

    // (begin inline source)
    void sendPacket(
        const unsigned char *payload, // The payload of the packet to be sent
        unsigned numBytes );    // Number of bytes in the payload
    // (end inline source)

    //---------------------------------------------------------
    // Method: ::registerRxCallback()
    //
    // This method is used to register a callback method which will be called
    // from the VsiEthGateway upon receiving a packet from the peer connection.
    // This method must be called after constructing the VsiEthGateway object.
    //---------------------------------------------------------

    // (begin inline source)
    void registerRxCallback(
        void *context,
            // Pointer to the class object that the "callback" method is a
            // member of.
        VsiEthGatewayRxCallbackType callback )
            // The method that will be registered as a callback method which
            // will be called on the event of receiving a packet.
            //
            // This is a pointer to a function with the following profile,
            // static void <methodName> (
            //     unsigned char *payload,
            //       // The payload of the incoming packet
            //     unsigned numBytes,
            //       // The number of bytes of the payload
            //     void *context )
            //       // This is the context that is passed in this method’s
            //       // arguments. This will be used to get a pointer to the
            //       // class object that receives the packet.
    {
        dRecvEthernetPacketContext = context;
        dRecvEthernetPacket = callback;
    }
    // (end inline source)

    //---------------------------------------------------------
    // Error Handlers
    //---------------------------------------------------------

    void errorOnTransport(const char *functionName, int line, const char *file)
    {   char messageBuffer[1024];
        sprintf(messageBuffer, "%s: Error on transport socket [line #%d of '%s'].\n",
                functionName, line, file);
        VSI_REPORT_FATAL(MSG_VSI_ETH_GATEWAY, messageBuffer);}

    void errorOnTransportPhase(const char *functionName, tlm_phase expectedPhase, tlm_phase actualPhase,
        int line, const char *file)
    {   char messageBuffer[1024];
        VsiTlmCommon::errorOnTransportPhase(
            messageBuffer, functionName, "rxFrameSocket",
            expectedPhase, actualPhase, line, file);
        VSI_REPORT_FATAL(MSG_VSI_ETH_GATEWAY, messageBuffer);}

    void errorUnexpectedRxPacket( const char *functionName ) {  
        char messageBuffer[1024];
        sprintf( messageBuffer, "%s: Received an unexpected RX packet at a time when the "
            "'expected RX packet' queue was empty.", functionName );
        VSI_REPORT_FATAL( MSG_VSI_ETH_GATEWAY, messageBuffer ); }

    void errorDestPeerNotInitialized( const char *functionName,
        int line, const char *file )
    {   char messageBuffer[1024];
        sprintf( messageBuffer, "%s: Attempting to call '::sendPacket()' "
            "before destination peer has been initialized. "
            "Please call '::setDestination()' first [line #%d of '%s'].",
            functionName, line, file );
        VSI_REPORT_FATAL( MSG_VSI_ETH_GATEWAY, messageBuffer ); }
};
#endif // _VsiEthGateway_h
