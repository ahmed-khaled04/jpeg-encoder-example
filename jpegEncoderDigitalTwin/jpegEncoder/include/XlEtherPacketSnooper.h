//============================================================================
// @(#) $Id: XlEtherPacketSnooper.h 2029 2023-01-31 01:05:57Z jstickle $
//============================================================================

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
// be copied, distributed, or otherwise disclosed outside of the Customer's //
// facilities without the express written permission of SISW, and may not   //
// be used in any way not expressly authorized by SISW.                     //
//--------------------------------------------------------------------------//


#ifndef _XlEtherPacketSnooper_h
#define _XlEtherPacketSnooper_h

#ifdef _WIN32
    #include <winsock.h>
#else
    #include <arpa/inet.h>
#endif
#include <string.h>

#include "XlVipUtilityClasses.h"

//__________________                                         _________________  
// class EtherFrame \_______________________________________/ johnS 12-10-2010
//
// See specific definition for this class at the end of this file after
// definitions of subordinate 802.3 IPV4 classes that serve this class.
//
// But first, some terminology:
//
// - 'frame':  Simply an IP packet enveloped with 802.3 preamble, CRC,
//             interframe gap.
// - 'packet': An IPV4 packet
// - 'buffer': A chunk of a packet which can span into the text packet of
//             more than one is in the queue. buffers are the containers that
//             carry packet data over the TLM-2.0 socket directly into the
//             transactor. They are sized according to a nice "sweet spot"
//             size of the connection between host and emulator.
//----------------------------------------------------------------------------

//----------------------------------------------------------------------------
// Topic: Tracing transaction waveforms
//
// You will note that several of the packet classes have ::trace() methods.
// These methods manage recursive tracing of ethernet packet content to IEEE
// standard SCV TR streams. Any transactions so trace can then be displayed
// in the Visualizer waveform viewing tool when simulations are run on Questa
// with this feature enabled.
//----------------------------------------------------------------------------

using namespace XlVip;

// This name space contains a set of classes to implement a network
// protocol analyzer/snooper. It implements a layered dump of snooped
// network packets - interpreting each layer of the protocol as the
// packet is unraveled.
namespace XlEtherPacketSnooper {

enum EtherFrameConsts {
    MIN_INTERFRAME_GAP    = 12,
//  PREAMBLE_NUM_BYTES    =  8,
    IPV4_ADDR_NUM_BYTES   =  4,
    IPV6_ADDR_NUM_BYTES   =  16,
    ETH_ADDR_NUM_BYTES    =  6,
    ETH_HEADER_NUM_BYTES  = 14,
    ETH_FCS_NUM_BYTES     =  4,
    ETH_PACKET_MIN_BYTES  = 60, // excluding FCS
    ETH_PACKET_MAX_BYTES  = 2048
};

//__________________                                         _________________  
// class Ipv4Packet \_______________________________________/ johnS 12-10-2010
//----------------------------------------------------------------------------

class Ipv4Packet {
  public:
    enum IpProtocol {
        ICMP = 1,
        TCP  = 6,
        UDP  = 17,
        VRRP = 112,
        IGMP = 2
    };

  public:
    unsigned char verLength; // IP version, IP header length (in 32 bit words).
    unsigned char tos;       // Formerly "type-of-service", now "differentiated
                             // services code point"
    unsigned short totalLength;    // Total size (in bytes) of entire datagram
                                   // including header and data.
    unsigned short fragId;   // Identification field primarily used for
                                   // uniquely identifying fragments of an
                                   // original IP datagram.

    // Flags field + fragment offset field. 3 LSBs are a flag field used to
    // control or identify fragments. They are (in order, from high order to
    // low order):
    //   bit 0: Reserved; must be zero.
    //   bit 1: Don't Fragment (DF)
    //   bit 2: More Fragments (MF)
    //
    // The fragment offset field, measured in units of eight-byte blocks,
    // is 13 bits long and specifies the offset of a particular fragment
    // relative to the beginning of the original unfragmented IP datagram.
    unsigned short fragFlags;

    unsigned char timeToLive;      // Time-to-live field helps prevent datagrams
                                   // from persisting.
    unsigned char ipProtocolType;  // Protocol used in the data portion of the
                                   // IP datagram.
    unsigned short headerChecksum; // Header checksum.

    unsigned char srcAddr[IPV4_ADDR_NUM_BYTES];  // IPV4 source address.
    unsigned char destAddr[IPV4_ADDR_NUM_BYTES]; // IPV4 destination address.

    unsigned char  payload[1]; // Payload.

    void print( const PayloadPrinter *printer, unsigned indentLevel = 0 ) const;
    void trace( void *trGeneratorHandle ); // Trace method for SCV TR streams
    unsigned short calculateChecksum(){

        unsigned short savedChecksum = headerChecksum;
        headerChecksum = htons(0); // Needs to be zero'ed during calculation.

        unsigned char *headerBytes = (unsigned char *)this;
        unsigned shiftHelper, checksum = 0;
        for(unsigned i=0; i<(verLength & 0x0F)*4; i+=2) 
        {
            shiftHelper = ((unsigned char *)headerBytes)[i];
            shiftHelper = shiftHelper << 8;
            checksum += shiftHelper + ((unsigned char *)headerBytes)[i+1];
        }
        //After summation, we take carry bits and add them to the sum
        while(checksum >> 16) 
            checksum = (checksum & 0xFFFF) + (checksum >> 16);

        // Restore original checksum (which had to be zeroed during
        // calculation) so that this function has no side effect of altering
        // the packet itself.
        headerChecksum = savedChecksum;

        unsigned short checksumFinal = ~checksum;
        return checksumFinal;
    }
};

//_________________                                          _________________  
// class ArpPacket \________________________________________/ johnS 12-10-2010
//----------------------------------------------------------------------------

class ArpPacket {
  public:
    enum Htype { ETHERNET = 1 };
    enum Ptype {
        IPV4 = 0x0800,
        ARP  = 0x0806,
        RARP = 0x0835,
        IPV6 = 0x86dd
    };

    unsigned short htype;     // Link layer protocol type.
    unsigned short ptype;     // Protocol type.
    unsigned char  hlen;      // Hardware address length.
    unsigned char  plen;      // Protocol address length.
    unsigned short operation; // Sender operation: 1 request, 2 reply.
    unsigned char  sha[ETH_ADDR_NUM_BYTES];  // Sender hardware address.
    unsigned char  spa[IPV4_ADDR_NUM_BYTES]; // Sender protocol address.
    unsigned char  tha[ETH_ADDR_NUM_BYTES];  // Target hardware address.
    unsigned char  tpa[IPV4_ADDR_NUM_BYTES]; // Sender protocol address.

    void print( const PayloadPrinter *printer, unsigned indentLevel = 0 ) const;
    void trace( void *trGeneratorHandle ); // Trace method for SCV TR streams
};

//____________________                                        ________________  
// class VlanTfPacket \______________________________________/ johnS 8-23-2015
//----------------------------------------------------------------------------

class VlanTfPacket {
  public:
    enum ProtocolType {
        IPV4   = 0x0800,
        ARP    = 0x0806,
        RARP   = 0x0835,
        IPV6   = 0x86dd
    };

    unsigned short tagControlInfo;
        //  [3] PCP - Priority code point
        //  [1] DEI - Drop eligible indicator
        // [12] VID - VLAN identifier

    unsigned short protocol;                     // Packet type ID.

    unsigned char  payload[1]; // Payload.

    void print( const PayloadPrinter *printer, unsigned indentLevel = 0 ) const;
};

//__________________                                          ________________  
// class Ipv6Packet \________________________________________/ johnS 9-26-2012
//----------------------------------------------------------------------------

class Ipv6Packet {
  public:
    enum Ipv6Protocol {
        HOPOPT = 0x00,
        ICMP   = 0x01,
        TCP    = 0x06,
        UDP    = 0x11,
        ICMPv6 = 0x3a
    };

    unsigned verTrafficClassFlowLabel;
        //  [4] IP version: always the constant '6'
        //  [8] Traffic Class: Similar to old 'tos' of IPV4,
        //      later to become {[6]DSCP, [2]ECN}
        // [20] Flow Label
    unsigned short payloadLength;  // Total size (in bytes) of entire datagram
                                   // including header an data. 0 for jumbo
                                   // payloads whose size is then given
                                   // in extension header
    unsigned char nextHeader; // Like IPV4 'prototype type': i.e. the protocol
                              // used in the data portion of the IP datagram.
    unsigned char hopLimit;   // Same as 'time to live' in IPV4.

    unsigned char srcAddr[IPV6_ADDR_NUM_BYTES];  // IPV6 source address.
    unsigned char destAddr[IPV6_ADDR_NUM_BYTES]; // IPV6 destination address.

    unsigned char  payload[1]; // Payload.

    void print( const PayloadPrinter *printer, unsigned indentLevel = 0 ) const;
    void trace( void *trGeneratorHandle ); // Trace method for SCV TR streams
};

//_________________                                          _________________  
// class UdpPacket \________________________________________/ johnS 12-10-2010
//----------------------------------------------------------------------------

class UdpPacket {
    enum UdpPort {
        DNS = 53,
        BOOTP_SERVER = 67,
        BOOTP_CLIENT = 68,
        MCAST_DNS    = 5353
    };

  public:
    unsigned short srcPort;  // Source port #.
    unsigned short destPort; // Destination port #.
    unsigned short length;   // Datagram length in bytes (header+data)
    unsigned short checksum; // Datagram checksum (header+data)

    unsigned char  payload[1]; // Payload.

    void print( const PayloadPrinter *printer, unsigned indentLevel = 0 ) const;
};

//___________________                                        _________________  
// class EtherPacket \______________________________________/ johnS 12-10-2010
//
// This class can be used as an overlay template for a raw EtherPacket payload
// (excluding preamble, CRC, interframe gap). This is useful when snooping a
// payload by casting the payload pointer directly this class then unraveling
// the packet layers starting with the destAddr field of the Ether frame
// itself.
//
// For example this can be used to do protocol analysis (snooping) of packets
// processed in QEMU's ethernet NIC code using the ::print() function below.
//----------------------------------------------------------------------------

class EtherPacket {
  public:
    enum ProtocolType {
        IPV4   = 0x0800,
        ARP    = 0x0806,
        RARP   = 0x0835,
        VLANTF = 0x8100,
        IPV6   = 0x86dd,
        RAWETH = 0x88B5
    };

    unsigned char  destAddr[ETH_ADDR_NUM_BYTES]; // Destination MAC address.
    unsigned char  srcAddr[ETH_ADDR_NUM_BYTES];  // Source MAC address.
    unsigned short protocol;                     // Packet type ID.
    unsigned char  payload[1];                   // Payload.

    void print( const PayloadPrinter *printer, unsigned indentLevel = 0 ) const;
    void trace( void *trGeneratorHandle ); // Trace method for SCV TR streams
};

//__________________                                         _________________  
// class EtherFrame \_______________________________________/ johnS 12-10-2010
//
// This class envelopes class EtherPacket above into a an 802.3 Ethernet frame.
// Its functions support statefully serving out bytes of the frame one byte
// at a time (see getNextByte() below).
//----------------------------------------------------------------------------

class EtherFrame {
  private:
    const EtherPacket *dPacket;
    unsigned char dInterframeGap;

    unsigned dPacketTotalNumBytes; // Total ether packet size including,
                                   // dest MAC, src MAC, type,
                                   // IP packet payload

    unsigned dTotalFrameNumBytes; // Total etherframe size including,
                                  // preamble, dest MAC, src MAC, type,
                                  // IP packet payload, CRC, interframe gap
    unsigned dNumBytesProcessed,
             dNumPacketBytesProcessed,
             dNumCrcBytesProcessed;
  public:
    //---------------------------------------------------------
    // Constructors/Destructors

    EtherFrame( const unsigned char *packet,
        unsigned char interframeGap=MIN_INTERFRAME_GAP )
      : dPacket((EtherPacket *)packet),
        dInterframeGap(interframeGap),
        dTotalFrameNumBytes(0),
        dNumBytesProcessed(0),
        dNumPacketBytesProcessed(0),
        dNumCrcBytesProcessed(0)
    {   recomputePacketTotalNumBytes(); }

    void recomputePacketTotalNumBytes(){
        EtherPacket::ProtocolType protocolType
             = (EtherPacket::ProtocolType)ntohs(dPacket->protocol);

        unsigned packetNumBytes = 0;

        if( protocolType == EtherPacket::IPV4 ) {

            Ipv4Packet *ipPacket = (Ipv4Packet *)dPacket->payload;
            packetNumBytes = ntohs(ipPacket->totalLength);

            dPacketTotalNumBytes =
                sizeof(dPacket->destAddr) +  // for EtherPacket header
                sizeof(dPacket->srcAddr)  +
                sizeof(dPacket->protocol) +
                packetNumBytes;              // for whole IPv4 packet
        }
        else if( protocolType == EtherPacket::ARP ) {

            ArpPacket *arpPacket = (ArpPacket *)dPacket->payload;
            packetNumBytes = 
                sizeof(arpPacket->htype) +
                sizeof(arpPacket->ptype) +
                sizeof(arpPacket->hlen) +
                sizeof(arpPacket->plen) +
                sizeof(arpPacket->operation) +
                sizeof(arpPacket->sha) +
                sizeof(arpPacket->spa) +
                sizeof(arpPacket->tha) +
                sizeof(arpPacket->tpa);

            dPacketTotalNumBytes =
                sizeof(dPacket->destAddr) +  // for EtherPacket header
                sizeof(dPacket->srcAddr)  +
                sizeof(dPacket->protocol) +
                packetNumBytes;              // for whole ARP packet
        }
        else if( protocolType == EtherPacket::VLANTF ) {
            VlanTfPacket *vlanTfPacket = (VlanTfPacket *)dPacket->payload;

            packetNumBytes = sizeof(vlanTfPacket->tagControlInfo);

            protocolType
                = (EtherPacket::ProtocolType)ntohs(vlanTfPacket->protocol);

            if( protocolType == EtherPacket::IPV4 ) {
                Ipv4Packet *ipPacket = (Ipv4Packet *)dPacket->payload;
                packetNumBytes += ntohs(ipPacket->totalLength);
            }
            else if( protocolType == EtherPacket::ARP ) {
                ArpPacket *arpPacket = (ArpPacket *)dPacket->payload;
                packetNumBytes += 
                    sizeof(arpPacket->htype) +
                    sizeof(arpPacket->ptype) +
                    sizeof(arpPacket->hlen) +
                    sizeof(arpPacket->plen) +
                    sizeof(arpPacket->operation) +
                    sizeof(arpPacket->sha) +
                    sizeof(arpPacket->spa) +
                    sizeof(arpPacket->tha) +
                    sizeof(arpPacket->tpa);
            }
            else if( protocolType == EtherPacket::IPV6 ) {

                Ipv6Packet *ipPacket = (Ipv6Packet *)dPacket->payload;
                packetNumBytes += ntohs(ipPacket->payloadLength);
            }

            dPacketTotalNumBytes =
                sizeof(dPacket->destAddr) +  // for EtherPacket header
                sizeof(dPacket->srcAddr)  +
                sizeof(dPacket->protocol) +
                packetNumBytes;              // for whole VLAN tagged packet
        }
        else if( protocolType == EtherPacket::IPV6 ) {

            Ipv6Packet *ipPacket = (Ipv6Packet *)dPacket->payload;
            packetNumBytes = ntohs(ipPacket->payloadLength);

            // Note: For IPv6 packets, the 'payloadLength' only includes
            // number of bytes in the payload *not* the IPv6 header itself,
            // whereas in contrast IPv4's 'totalLength' includes payload
            // *and* the IPv4 header itself.
            dPacketTotalNumBytes =
                sizeof(dPacket->destAddr) +  // for EtherPacket header
                sizeof(dPacket->srcAddr)  +
                sizeof(dPacket->protocol) +

                // for IPv6 packet header
                sizeof(ipPacket->verTrafficClassFlowLabel) +
                sizeof(ipPacket->payloadLength)            +
                sizeof(ipPacket->nextHeader)               +
                sizeof(ipPacket->hopLimit)                 +
                sizeof(ipPacket->srcAddr)                  +
                sizeof(ipPacket->destAddr)                 +

                packetNumBytes;  // for IPv6 packet payload only
        }
        else if ( protocolType == EtherPacket::RAWETH )
        {
            dPacketTotalNumBytes =
                sizeof(dPacket->destAddr) +  // for EtherPacket header
                sizeof(dPacket->srcAddr)  +
                sizeof(dPacket->protocol) ;
                // For Raw Ethernet, this function only computes the number of
                // bytes in the Ethernet header and FCS. The payload size is
                // determined externally.

        }
        else errorUnsupportedEtherFrameProtocol( protocolType );


        // Pad to minimum Ethernet packet size if needed
        if (dPacketTotalNumBytes < ETH_PACKET_MIN_BYTES)
        {
            dPacketTotalNumBytes = ETH_PACKET_MIN_BYTES;
        }
        
        dPacketTotalNumBytes += ETH_FCS_NUM_BYTES; // Add Ethernet FCS bytes
        
        // For now we only handle IPV4 packets
        dTotalFrameNumBytes =
//          PREAMBLE_NUM_BYTES +           // for preamble
            dPacketTotalNumBytes +
            sizeof(dInterframeGap);        // for interframe gap

    }

    ~EtherFrame() {}

    //---------------------------------------------------------
    // Accessors                               -- johnS 7-20-12

    const EtherPacket *packet() const { return dPacket; }
    unsigned packetTotalNumBytes() const { return dPacketTotalNumBytes; }
    void setPacketTotalNumBytes(unsigned numBytes) { 
                                            dPacketTotalNumBytes = numBytes; }
    unsigned getChecksum() const { 
        unsigned checksum = 0;
        memcpy (
            &checksum,
            (unsigned char *)dPacket + dPacketTotalNumBytes - ETH_FCS_NUM_BYTES,
            ETH_FCS_NUM_BYTES );
        return checksum; 
    }
    void setChecksum(unsigned checksum) { 
        memcpy ( 
            (unsigned char *)dPacket + dPacketTotalNumBytes - ETH_FCS_NUM_BYTES, 
            &checksum, 
            ETH_FCS_NUM_BYTES );
    }
    //---------------------------------------------------------
    // Method: ::calculateChecksum()
    // Function to calculate the checksum (Frame Check Sequence) 
    // of the EtherFrame
    //---------------------------------------------------------
    unsigned calculateChecksum()
    {
        // Initial CRC value (all 1's)
        unsigned int crc = 0xFFFFFFFF;
        
        // Process each byte in the packet
        for (unsigned int i = 0; i < dPacketTotalNumBytes - ETH_FCS_NUM_BYTES; i++) {
            // XOR the byte into the least significant byte of the CRC
            crc ^= ((unsigned char *)dPacket)[i];
            
            // Process each bit (LSB first)
            for (int j = 0; j < 8; j++) {
                if (crc & 1) {
                    // If LSB is 1, shift right and XOR with the polynomial
                    // Reversed polynomial (0x04C11DB7)
                    crc = (crc >> 1) ^ 0xEDB88320; 
                } else {
                    // If LSB is 0, just shift right
                    crc = crc >> 1;
                }
            }
        }
        
        // Final one's complement
        return ~crc;
    }


    //---------------------------------------------------------
    // ::serveNextByte()                       -- johnS 7-20-12
    //
    // This function does stateful serving out of an 802.3 EtherFrame
    // payload including preamble, dest MAC, src MAC, ..., CRC, interframe gap
    // one byte at a time.
    //---------------------------------------------------------

    unsigned short serveNextByte(
        unsigned char *nextByte, unsigned &isLastByte  ){

        unsigned short numClocks = 0;
        isLastByte = 0;

        // if( we're still in preamble ) ...
//      if( dNumBytesProcessed < PREAMBLE_NUM_BYTES ) {
//          if( dNumBytesProcessed < PREAMBLE_NUM_BYTES-1 ) *nextByte = 0x55;
//          else *nextByte = 0xd5;
//          numClocks++;
//      }
        // Bump numClocks to account for preamble.
        if( dNumBytesProcessed == 0 ) numClocks += 8;

        // else if( we're in payload - before interframe gap ) ...
        if( dNumBytesProcessed < dTotalFrameNumBytes
             - sizeof(dInterframeGap) ) {
            *nextByte = ((unsigned char *)dPacket)[dNumPacketBytesProcessed++];
            numClocks++;
        }

        // else if( we're in interframe gap ) ...
        else if( dNumBytesProcessed < dTotalFrameNumBytes ) {
            *nextByte = dInterframeGap;
            numClocks += dInterframeGap;
            isLastByte = 1;
        }

        ++dNumBytesProcessed;

        return numClocks;
    }
    

    void reset(){ dNumBytesProcessed =
         dNumPacketBytesProcessed = dNumCrcBytesProcessed = 0; }

  private:

    //---------------------------------------------------------
    // Error Handlers                          -- johnS 7-20-12
    //---------------------------------------------------------

    void errorUnsupportedEtherFrameProtocol( unsigned short protocol ) {
        fprintf( stdout, "ETH-FATAL: XlEtherPacketSnooper::EtherFrame() "
            "Unsupported protocol (=%d) - only 802.3 IPv4, IPv6 protocols "
            "handled for now.\n", protocol );
    }
};

//__________________                                             _____________  
// class IcmpPacket \___________________________________________/ johnS 1-1-11
//----------------------------------------------------------------------------

class IcmpPacket {
    enum IcmpType {
        ECHO_REPLY           = 0,
        DEST_UNREACHABLE     = 3,
        SOURCE_QUENCH        = 4,
        REDIRECT_MESSAGE     = 5,
        ECHO_REQUEST         = 8,
        ROUTER_ADVERTISEMENT = 9,
        ROUTER_SOLICITATION  = 10,
        TIME_EXCEEDED        = 11,
        TRACEROUTE           = 30
    };

  public:
    unsigned char  type;       // Type[8]
    unsigned char  code;       // Code[8]
    unsigned short checksum;   // ICMP checksum (ICMP header+data only)
    unsigned char  payload[1]; // Payload.

    void print( const PayloadPrinter *printer, unsigned indentLevel = 0 ) const;
};

//_________________                                             ______________  
// class TcpPacket \___________________________________________/ johnS 1-11-11
//----------------------------------------------------------------------------

class TcpPacket {

  public:
    unsigned short srcPort;    // Source port #.
    unsigned short destPort;   // Destination port #.
    unsigned       seqNumber;  // Sequence number.
    unsigned       ackNumber;  // Acknowledgement number
    unsigned char  dataOffset; // Data offset (4 LSBs only - 4 MSBs reserved).
    unsigned char  flags;      // TCP flags.
    unsigned short windowSize; // Receive window size.
    unsigned short checksum;   // TCP packet checksum (header+data)
    unsigned short urgentPtr;  // Urgent pointer.

    unsigned char  payload[1]; // Payload.

    void print( const PayloadPrinter *printer, unsigned indentLevel = 0 ) const;
};

//_________________                                             ______________  
// class IgmpPacket \___________________________________________/ satarek 23-2-26
//----------------------------------------------------------------------------

class IgmpPacket {
  public:
    enum IgmpType {
        MEMBERSHIP_QUERY         = 0x11,
        MEMBERSHIP_REPORT_V2     = 0x16,
        LEAVE_GROUP              = 0x17
    };

  public:
    unsigned char  type;           // IGMP message type (Query, Report, Leave, etc)
    unsigned char  maxResponseTime; // Max time (in tenths of seconds) for response
    unsigned short checksum;       // IGMP message checksum
    unsigned char  groupAddr[IPV4_ADDR_NUM_BYTES];  // Multicast group IP address
                                    // (0.0.0.0 for general queries)

    unsigned char  payload[1];     // Payload (for future extensions or multiple groups)

    void print( const PayloadPrinter *printer, unsigned indentLevel = 0 ) const;
    unsigned short calculateChecksum()
    {
        checksum = 0;
        unsigned char *headerBytes = (unsigned char *)this;
        unsigned sum = 0;
        unsigned len = sizeof(IgmpPacket);
        for(unsigned i = 0; i < len; i += 2)
        {
            unsigned short w = ((unsigned char *)headerBytes)[i] << 8;
            if (i + 1 < len)
                w |= ((unsigned char *)headerBytes)[i+1];
            sum += w;
        }
        while (sum >> 16)
            sum = (sum & 0xFFFF) + (sum >> 16);
        unsigned short checksumFinal = ~sum;
        return checksumFinal;
    }
};

}

#endif // _XlEtherPacketSnooper_h
