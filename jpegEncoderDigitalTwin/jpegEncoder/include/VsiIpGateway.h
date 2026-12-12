//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiTcpUpGateway_h
#define _VsiTcpUpGateway_h

#include "VsiCommon.h"
#include "VsiEthTransportAdapter.h"
#include "VsiTcpGateway.h"
#include "VsiUdpGateway.h"
#include "VsiIgmpGateway.h"

#ifdef VSI_SYSTEM_C_CLIENT
#include "systemc.h"
#endif

static unsigned char broadcastMacAddr[] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff};
static const unsigned char defaultEtherFrame[] = 
{
                                    // EtherFrame {
0x52, 0x54, 0x00, 0x12, 0x34, 0x56, //   Destination MAC address.
0x52, 0x55, 0x0a, 0x00, 0x02, 0x02, //   Source MAC address.
0x08, 0x00,                         //   Protocol type. (IPV4)
                                    //   Ipv4Packet {
0x45,                               //     IP version[4], IP header length[4]
0x10,                               //     Type-of-service
0x00, 0x44,                         //     Total length (68 bytes) of datagram
0x00, 0x00,                         //     Fragment ID
0x00, 0x00,                         //     Fragment flags[3], offset[13]
0x40,                               //     Time-to-live persistence counter
0x06,                               //     IP protocol type (TCP)
0x8d, 0xca,                         //     Header checksum
0x0a, 0x00, 0x02, 0x02,             //     IPV4 source address
0xff, 0xff, 0xff, 0xff,             //     IPV4 destination address
                                    //     TcpPacket {
0x00, 0x00,                         //       srcPort
0x00, 0x00,                         //       destPort
0x00, 0x00,                         //       seqNumber
0x00, 0x00,                         //       ackNumber
0x05,                               //       dataOffset
0x00,                               //       flags
0x05, 0xB4,                         //       windowSize
0x00, 0x00,                         //       checksum
0x00, 0x00,                         //       urgentPtr
// TCP/UDP Payload (48 bytes)
0xA5, 0xC3, 0xA5, 0xC3, 0xA5, 0xC3, 0xA5, 0xC3,
0xA5, 0xC3, 0xA5, 0xC3, 0xA5, 0xC3, 0xA5, 0xC3,
0xA5, 0xC3, 0xA5, 0xC3, 0xA5, 0xC3, 0xA5, 0xC3,
0xA5, 0xC3, 0xA5, 0xC3, 0xA5, 0xC3, 0xA5, 0xC3 };

#define NUM_ATTEMPTS                 100
#define ARP_REQUEST             	  1
#define ARP_REPLY               	  2
#define ARP_REPLY_WAIT_IN_NS          100
#define MAX_ARP_WAIT                  100000000
#define ARP_REPLY_TIMEOUT_IN_NS       (3*ARP_REPLY_WAIT_IN_NS)
#define MAX_ARP_TIMEOUT               300000000
#define MAC_ADDRESS_STRING_SIZE 	  18
#define IP_ADDRESS_STRING_SIZE        16
#define IPV4_HEADER_LEN               20
#define IPV4_TCP_HEADER_LEN           20
#define IPV4_UDP_HEADER_LEN           8
#define ARP_PACKET_SIZE               42
#define MORE_FRAGMENTS_FLAG_POSITION  13
#define MSG_VSI_ETH_IPV4_GATEWAY      "VSI-ETH-GATEWAY"

enum TimeoutStrategy
{
    TRUNCATED_BINARY_EXPONENTIAL_BACKOFF = 0,
    TRUNCATED_QUADRATIC_BACKOFF          = 1
};
enum PortType
{
    TCP_PORT = 0,
    UDP_PORT = 1
};

typedef void (*VsiIpGatewayTxCallbackType) (EtherPacket * sentEtherPacket,
                                                unsigned sentEtherPacketNumBytes,
                                                void *context);
typedef void (*VsiIpGatewayRxCallbackType) (unsigned char *payload,
                                                unsigned numBytes,
                                                unsigned short destPortNumber,
                                                unsigned short srcPortNumber,
                                                void *context);

using namespace XlEtherPacketSnooper;

extern pthread_mutex_t sendPacketLock;
extern pthread_mutex_t flagSetLock;

class VsiIpGateway
#ifdef VSI_SYSTEM_C_CLIENT
: public sc_module 
#endif
{
	friend class VsiTcpGateway;
    friend class VsiUdpGateway;
    friend class VsiIgmpGateway;
	
	public:
#ifdef VSI_SYSTEM_C_CLIENT
	SC_HAS_PROCESS(VsiIpGateway);
#endif

	VsiIpGateway(
#ifdef VSI_SYSTEM_C_CLIENT
    sc_module_name name,
#endif
    VsiEthTransportAdapter* transportAdapter,
    unsigned char macAddress[],
    unsigned char ipAddress[]
	);
	~VsiIpGateway();

	private:

    VsiTcpGateway  * tcpGateway;
    VsiUdpGateway  * udpGateway;
    VsiIgmpGateway * igmpGateway;
    VsiEthTransportAdapter* dTransportAdapter;
    
    // My own MAC and IP addresses and socket port
    unsigned char myMacAddress[ETH_ADDR_NUM_BYTES];
    unsigned char myIpAddress[IPV4_ADDR_NUM_BYTES];

    // Destination MAC and IP addresses and socket port
    unsigned char destMacAddress[ETH_ADDR_NUM_BYTES];
    unsigned char destIpAddress[IPV4_ADDR_NUM_BYTES];
    
    unsigned etherPacketNumBytes;

    // The following are used to hold the received packets
    EtherFrame*  receivedEtherIpv4Frame;
    EtherPacket* receivedEtherIpv4Packet;
    Ipv4Packet*  receivedIpv4Packet;

    // The following are used to hold the sent packets
    EtherFrame*  etherFrame;
    EtherPacket* etherPacket;
    Ipv4Packet* ipv4Packet;

    EtherFrame*  receivedEtherArpFrame;
    EtherPacket* receivedEtherArpPacket;

    std::vector<uint16_t> udpPorts;
    std::vector<uint16_t> tcpPorts;
    std::map <uint16_t, uint16_t> portMap;

    std::set<uint16_t> initializedMulticastPorts;

    bool receivedArpReply;
    bool isGatewayTerminated;
    std::map <std::string, unsigned char*> arpTable;

    pthread_t ackThreadId;
    pthread_t arpReplyThreadId;

    time_t begin;
    time_t end;

    VsiIpGatewayRxCallbackType dRecvEthernetPacket;
    void *dRecvEthernetPacketContext;

    VsiIpGatewayTxCallbackType dSendEthernetPacket;
    void *dSendEthernetPacketContext;

    //---------------------------------------------------------
    // Helper functions for multicast support
    //---------------------------------------------------------
    bool isMulticastIp(unsigned char ipAddr[IPV4_ADDR_NUM_BYTES]);
    static void convertMulticastIpToMac(unsigned char multicastIp[IPV4_ADDR_NUM_BYTES],
                                        unsigned char multicastMac[ETH_ADDR_NUM_BYTES]);
    bool isMulticastDestination(unsigned char destIp[IPV4_ADDR_NUM_BYTES]);
    bool isUnicastDestination(unsigned char destIp[IPV4_ADDR_NUM_BYTES]);
    void initializeMulticastPort(unsigned char multicastIp[IPV4_ADDR_NUM_BYTES], 
                                 unsigned short multicastPortNumber);
    static std::string convertIpAddressToString(unsigned char ipAddr[IPV4_ADDR_NUM_BYTES]);

    //---------------------------------------------------------
    // Helper functions
    //---------------------------------------------------------
    static void setSrcIpAddress(EtherPacket *packet, unsigned char srcIpAddress[]);
    static void setDestIpAddress(EtherPacket *packet, unsigned char destIpAddress[]);
    static void setHeaderChecksum(EtherPacket *packet, unsigned short checksum);
    static unsigned short getIpv4HeaderLength(Ipv4Packet* ipPacket);
    static unsigned short getIpv4DataLength(Ipv4Packet* ipPacket);
    static bool getMoreFragmentsFlag(Ipv4Packet* ipPacket);
    static bool getFragmentId(Ipv4Packet* ipPacket);
    static uint64_t calculateNextTimeout(TimeoutStrategy timeoutStrategy, 
                                  uint64_t currentTimeout, uint64_t maxTimeout);
    uint16_t findCorrespondingSrcPortNumber(uint16_t destPortNumber);
    void constructInitialIpv4Frame();
    static void constructIpv4Packet(EtherPacket* packet,
                              unsigned char srcMacAddress[ETH_ADDR_NUM_BYTES],
                              unsigned char srcIpAddress[IPV4_ADDR_NUM_BYTES],
                              unsigned char destMacAddress[ETH_ADDR_NUM_BYTES],
                              unsigned char destIpAddress[IPV4_ADDR_NUM_BYTES],
                              bool isLastDataSegment = true,
                              unsigned numBytes = 0,
                              unsigned char ipProtocolType = Ipv4Packet::TCP);
    void constructArpRequestPacket(unsigned char destIpAddress[IPV4_ADDR_NUM_BYTES]);
    void constructArpReplyPacket();
    bool startArpOperation(unsigned char destIpAddress[IPV4_ADDR_NUM_BYTES], 
                          unsigned short destPortNumber, 
                          PortType portType = TCP_PORT);
    void fillOutArpTable(unsigned char destIpAddress[IPV4_ADDR_NUM_BYTES],
                         unsigned char destMacAddress[ETH_ADDR_NUM_BYTES]);
    void sendArpRequestPacket(unsigned char destIpAddress[IPV4_ADDR_NUM_BYTES]);  
    void sendImmediateReplyPacket();

  public:

    uint16_t tcpConnect(unsigned char destIpAddress[IPV4_ADDR_NUM_BYTES],
                        unsigned short destPortNumber,
                        unsigned short myPortNumber = 0);
    uint16_t tcpListen(unsigned short serverPortNumber);
    uint16_t tcpClose(unsigned short myPortNumber);
    void terminate();
    bool isTerminationOnGoing();
    bool isTerminated();

    uint16_t udpConnect(unsigned char destIpAddress[IPV4_ADDR_NUM_BYTES],
                        unsigned short destPortNumber,
                        unsigned short myPortNumber = 0);
    uint16_t udpBind(unsigned short serverPortNumber);
    
    void joinMulticastGroup(unsigned char multicastIp[IPV4_ADDR_NUM_BYTES], unsigned short multicastPortNumber);
    
    //---------------------------------------------------------
    // Wrappers for the Immediate reply thread
    //---------------------------------------------------------
    static void* sendImmediateReplyPacketWrapper(void *context)
    {
        VsiIpGateway *me = reinterpret_cast<VsiIpGateway *>(context);
        me->sendImmediateReplyPacket();
        return NULL;
    }

    //---------------------------------------------------------
    // Methods used to register callbacks
    // Those methods should be used by VsiEthernetGateway
    // to register its callbacks sendEtherTrans() and recvEthernetPacket()
    //---------------------------------------------------------
    void registerTxCallback(void *context, VsiIpGatewayTxCallbackType callback)
    {
        dSendEthernetPacketContext = context;
        dSendEthernetPacket = callback;
    }
    void registerRxCallback(void *context, VsiIpGatewayRxCallbackType callback)
    {
        dRecvEthernetPacketContext = context;
        dRecvEthernetPacket = callback;
    }
    
    //---------------------------------------------------------
    // Callbacks used by VsiTcpGateway and VsiUdpGateway
    //---------------------------------------------------------
    void recvEthernetPacket(unsigned char *payload,
                            unsigned numBytes,
                            unsigned short destPortNumber,
                            unsigned short srcPortNumber);
    void sendEtherTrans(unsigned int portIndex);
    
    //---------------------------------------------------------
    // Main packet send/receive functions
    // Those methods should be used by VsiEthernetGateway
    // for sending and receiving packets
    //---------------------------------------------------------
    void sendEthernetPacket(unsigned short portNumber,
                            unsigned char *payload,
                            unsigned numBytes);
    void sendEthernetPacket(unsigned char multicastIp[IPV4_ADDR_NUM_BYTES],
                            unsigned char *payload,
                            unsigned numBytes,
                            unsigned short multicastPortNumber);
    void processReceivedPacket(EtherPacket * receivedEtherPacket, 
                               unsigned etherPacketNumBytes);

    //---------------------------------------------------------
    // Error Handlers
    //---------------------------------------------------------
    static void errorUnsupportedTimeoutStrategy(const char *functionName)
    {
        char messageBuffer[1024];
        sprintf(messageBuffer,
                "%s: Received unsupported timeout strategy.",
                functionName);
#if defined(VSI_SYSTEM_C_CLIENT) || defined(RAWC_REPORT_FATAL)
        VSI_REPORT_FATAL(MSG_VSI_ETH_IPV4_GATEWAY, messageBuffer); 
#else
        VSI_RT_ERROR(MSG_VSI_ETH_IPV4_GATEWAY, messageBuffer);
#endif
    }
};
#endif // _VsiTcpUpGateway_h
