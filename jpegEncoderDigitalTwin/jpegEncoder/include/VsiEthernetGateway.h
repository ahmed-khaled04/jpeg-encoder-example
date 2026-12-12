//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2025 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//
#ifndef _VsiEthernetGateway_h
#define _VsiEthernetGateway_h

#include "VsiEthTransportAdapter.h"
#include "VsiEthTransportAdapterTraits.h"
#include "VsiCommon.h"

#include <memory>
#include <string>

static const unsigned char rawEtherFrame[] = 
{
                                    // EtherFrame {
0x52, 0x54, 0x00, 0x12, 0x34, 0x56, //   Destination MAC address.
0x52, 0x55, 0x0a, 0x00, 0x02, 0x02, //   Source MAC address.
0x88, 0xB5,                         //   Protocol type. (Set to 0x88B5 for raw Ethernet - IEEE Std 802 – Local Experimental EtherType)
                                    //   Payload {
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00
};

#ifndef MSG_VSI_ETH_GATEWAY
#define MSG_VSI_ETH_GATEWAY   "VSI-ETH-GATEWAY"
#endif

#define MAC_ADDRESS_STRING_SIZE       18
#define RAW_ETHERNET_PACKET_HEADER_SIZE 14

#define MIN_ETHERNET_PADDED_PACKET_SIZE 60


using namespace XlEtherPacketSnooper;

typedef void (*VsiEthernetGatewayTxCallbackType) (EtherPacket * sentEtherPacket,
                                                  unsigned sentEtherPacketNumBytes,
                                                  void *context);
typedef void (*VsiEthernetGatewayRxCallbackType) (unsigned char *payload,
                                                  unsigned char *destMacAddress,
                                                  unsigned numBytes,
                                                  void *context);
typedef void (*VsiIpEthernetGatewayRxCallbackType) (unsigned char *payload,
                                                    unsigned numBytes,
                                                    unsigned short destPortNumber,
                                                    unsigned short srcPortNumber,
                                                    void *context);

// Generic relay callback. Invoked from processReceivedPacket() for every
// frame the gateway accepts (after FCS validation). The receiver may forward
// the frame to any external endpoint (e.g. a QEMU UDP socket, a pcap writer,
// another fabric, etc.). Keeps VsiEthernetGateway free of QEMU-specific code.
typedef void (*VsiEthernetGatewayRxRelayCallbackType) (EtherPacket *receivedEtherPacket,
                                                       unsigned numBytes,
                                                       void *context);

class VsiIpGateway;
class VsiEthernetGateway
{
	friend class VsiIpGateway;
public:
    template <typename TSession>
    VsiEthernetGateway(TSession session,
    const char* txConduitId,
    const char* rxConduitId,
    unsigned char macAddress[],
    unsigned char ipAddress[] = NULL)
    : dTransportAdapter(VsiEthTransportAdapterTraits<TSession>::create(session, txConduitId, rxConduitId, ipAddress != NULL)),
      ipGateway(nullptr)
    {
        VSI_DEBUG(MSG_VSI_ETH_GATEWAY, "Constructing Ethernet Gateway\n");
        isRawEthernetGateway = (ipAddress == NULL);
        memcpy(myMacAddress, macAddress, ETH_ADDR_NUM_BYTES);
        constructInitialEthernetPacket(&etherFrame, &etherPacket, macAddress, isRawEthernetGateway);

        dTransportAdapter->registerRxCallback(this, transportRxCallback);
        registerTxCallback(this, executeSendOperationCallback);

        if (!isRawEthernetGateway)
        {
            ipGateway = VsiEthTransportAdapterTraits<TSession>::createIpGateway(
                dTransportAdapter.get(), macAddress, ipAddress);
            initializeIpGateway(ipGateway);
        }
    }

    ~VsiEthernetGateway();

private:
    std::unique_ptr<VsiEthTransportAdapter> dTransportAdapter;
    VsiIpGateway* ipGateway;

    // Generic relay-mode controls (kept protocol-agnostic).
    //  - rxRelayCallback: optional sink invoked for every accepted RX frame.
    //  - useNonBlockingTxForRaw: when true, executeSendOperation() uses
    //    nb_transport_fw / nbTransportFw on the TX socket even when this
    //    gateway is configured for raw Ethernet (instead of b_transport).
    //    External relays (e.g. a bridge that injects frames received from an
    //    OS-level socket into the fabric) require non-blocking semantics to
    //    avoid blocking the simulator thread.
    VsiEthernetGatewayRxRelayCallbackType dRxRelayCallback{nullptr};
    void* dRxRelayCallbackContext{nullptr};
    bool isRawEthernetGateway;
    
    unsigned char myMacAddress[ETH_ADDR_NUM_BYTES];
    unsigned char destMacAddress[ETH_ADDR_NUM_BYTES];
    
    unsigned etherPacketNumBytes;

    EtherFrame*  etherFrame;
    EtherPacket* etherPacket;

    VsiEthernetGatewayRxCallbackType dRecvRawEthernetPacket;
    void *dRecvRawEthernetPacketContext;

    VsiIpEthernetGatewayRxCallbackType dRecvIpEthernetPacket;
    void *dRecvIpEthernetPacketContext;

    VsiEthernetGatewayTxCallbackType dSendEthernetPacket;
    void *dSendEthernetPacketContext;

    static void transportRxCallback(EtherPacket* packet, unsigned packetNumBytes, void* context);
    static void executeSendOperationCallback(EtherPacket* packet,
                                             unsigned packetNumBytes,
                                             void* context);
    static void sendEtherTransCallback(EtherPacket* packet, unsigned packetNumBytes, void* context);
    static void recvEthernetPacketCallback(unsigned char* payload,
                                           unsigned numBytes,
                                           unsigned short destPortNumber,
                                           unsigned short srcPortNumber,
                                           void* context);
    void initializeIpGateway(VsiIpGateway* gateway);

    //---------------------------------------------------------
    // Helper functions
    //---------------------------------------------------------
    static void setSrcMacAddress(EtherPacket *packet, unsigned char srcMacAddress[]);
    static void setDestMacAddress(EtherPacket *packet, unsigned char destMacAddress[]);
    static void constructInitialEthernetPacket(EtherFrame **frame,
                                               EtherPacket **packet,
                                               unsigned char macAddress[],
                                               bool rawEthernet);
    std::string convertMacAddressToString(unsigned char srcMacAddress[ETH_ADDR_NUM_BYTES]);
    static bool isCorrectFrameCheckSequence(EtherPacket *packet, unsigned packetTotalNumBytes);

  public:

    //---------------------------------------------------------
    // Methods used to register callbacks
    //---------------------------------------------------------
    void registerRxCallback(void *context, VsiEthernetGatewayRxCallbackType callback)
    {
        dRecvRawEthernetPacketContext = context;
        dRecvRawEthernetPacket = callback;
    }
    void registerRxCallback(void *context, VsiIpEthernetGatewayRxCallbackType callback)
    {
        dRecvIpEthernetPacketContext = context;
        dRecvIpEthernetPacket = callback;
    }
    void registerTxCallback(void *context, VsiEthernetGatewayTxCallbackType callback)
    {
        dSendEthernetPacketContext = context;
        dSendEthernetPacket = callback;
    }
    // Register a generic relay callback invoked for each accepted RX frame.
    // The callback receives the raw EtherPacket and
    // its total byte count. Pass callback=nullptr to detach.
    void registerRxRelayCallback(void *context,
                                 VsiEthernetGatewayRxRelayCallbackType callback)
    {
        dRxRelayCallbackContext = context;
        dRxRelayCallback = callback;
    }
    // Toggle non-blocking TLM transport on the TX path when this gateway is
    // operating in raw Ethernet mode. Required by external relays that inject
    // frames into the fabric from a non-SystemC/OS thread.
    void setUseNonBlockingTxForRaw(bool useNonBlocking)
    {
        dTransportAdapter->setUseNonBlockingTxForRaw(useNonBlocking);
    }
    // Used by integration code that binds transport-adapter endpoints.
    VsiEthTransportAdapter* getTransportAdapter() const { return dTransportAdapter.get(); }
    //---------------------------------------------------------
    // Callbacks used by VsiIpGateway
    //---------------------------------------------------------
    void recvEthernetPacket(unsigned char *payload,
                            unsigned numBytes,
                            unsigned short destPortNumber,
                            unsigned short srcPortNumber);
    void sendEtherTrans(EtherPacket * sentEtherPacket, unsigned sentEtherPacketNumBytes);
    // Forward an already-framed Ethernet packet without adding or removing FCS.
    void executeSendOperation(EtherPacket * sentEtherPacket, 
                              unsigned sentEtherPacketNumBytes);
    uint16_t tcpConnect(unsigned char destIpAddress[IPV4_ADDR_NUM_BYTES],
                        unsigned short destPortNumber,
                        unsigned short myPortNumber = 0);
    uint16_t tcpListen(unsigned short serverPortNumber);
    uint16_t tcpClose(unsigned short myPortNumber);
    uint16_t udpConnect(unsigned char destIpAddress[IPV4_ADDR_NUM_BYTES],
                        unsigned short destPortNumber,
                        unsigned short myPortNumber = 0);
    uint16_t udpBind(unsigned short serverPortNumber);
    void joinMulticastGroup(unsigned char multicastIp[IPV4_ADDR_NUM_BYTES], unsigned short multicastPortNumber);
    void terminate();
    bool isTerminationOnGoing();
    bool isTerminated();
    //---------------------------------------------------------
    // Main packet send/receive functions
    //---------------------------------------------------------
    void sendEthernetPacket(unsigned char destMacAddress[ETH_ADDR_NUM_BYTES], 
                            unsigned char* payload, 
                            unsigned numBytes);
    void sendEthernetPacket(unsigned char multicastIp[IPV4_ADDR_NUM_BYTES],
                            unsigned char* payload, 
                            unsigned numBytes,
                            unsigned short multicastPortNumber);
    void sendEthernetPacket(unsigned short portNumber,
                            unsigned char *payload,
                            unsigned numBytes);

    void processReceivedPacket(EtherPacket *receivedEtherPacket, 
                               unsigned receivedEtherPacketNumBytes);
};
#endif // _VsiEthernetGateway_h
