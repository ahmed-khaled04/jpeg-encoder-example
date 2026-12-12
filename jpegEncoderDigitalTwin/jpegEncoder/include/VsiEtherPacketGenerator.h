//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiEtherPacketGenerator_h
#define _VsiEtherPacketGenerator_h

#include <cstring>
#include "systemc.h"
#include "tlm.h"

#include "XlEtherPacketSnooper.h"

using std::string;

using XlEtherPacketSnooper::EtherFrame;
using XlEtherPacketSnooper::EtherPacket;
using XlEtherPacketSnooper::Ipv4Packet;
using XlEtherPacketSnooper::UdpPacket;

namespace VsiEtherPacketGenerator {

    //---------------------------------------------------------
    // Accessor functions for setting packet fields
    //---------------------------------------------------------

    void setSrcMacAddress(
            XlEtherPacketSnooper::EtherPacket *packet,
            unsigned char srcMacAddress[] );

    void setSrcIpAddress(
            XlEtherPacketSnooper::EtherPacket *packet,
            unsigned char srcIpAddress[] );

    void setDestMacAddress(
            XlEtherPacketSnooper::EtherPacket *packet,
            unsigned char destMacAddress[] );

    void setDestIpAddress(
            XlEtherPacketSnooper::EtherPacket *packet,
            unsigned char destIpAddress[] );

    void setHeaderChecksum(
            XlEtherPacketSnooper::EtherPacket *packet,
            unsigned short checksum );

    void calculateIpv4HeaderChecksum(
            XlEtherPacketSnooper::EtherPacket *packet );

    void setUdpData(
            XlEtherPacketSnooper::EtherFrame *udpFrame,
            unsigned char *payload,
            unsigned numBytes );

    void setUdpEthernetPacket(
            XlEtherPacketSnooper::EtherPacket *etherPacket,
            unsigned char srcMacAddress[],
            unsigned char srcIpAddress[],
            unsigned char destMacAddress[],
            unsigned char destIpAddress[] );

    void dumpPacket(
            tlm::tlm_analysis_port<tlm::tlm_generic_payload> *analysisPort,
            unsigned packetTotalNumBytes,
            const EtherPacket *packet );

    //------------------------------------------------------------------------
    // Here's a synthetic UDP/IP packet:

    static unsigned char aSyntheticUdpIpPacket[] = {
                                            // EtherFrame {
        0x52, 0x54, 0x83, 0xa0, 0xf3, 0xa1, //   Destination MAC address.
        0x52, 0x55, 0x0a, 0x00, 0x02, 0x02, //   Source MAC address.
        0x08, 0x00,                         //   Protocol type. (IPV4)
                                            //   Ipv4Packet {
        0x45,                               //     IP version[4], IP header length[4]
        0x10,                               //     Type-of-service
        0x00, 0x34,                         //     Total length (52 bytes) of datagram
        0x00, 0x07,                         //     Fragment ID
        0x00, 0x00,                         //     Fragment flags[3], offset[13]
        0x40,                               //     Time-to-live persistence counter
        0x11,                               //     IP protoocl type (UDP)
        0x8d, 0xca,                         //     Header checksum
        0x0a, 0x00, 0x02, 0x02,             //     IPV4 source address
        0xff, 0xff, 0xff, 0xff,             //     IPV4 destination address
                                            //     UdpPacket {
        0x00, 0x43,                         //       UDP source port#(BOOTP_SERVER-DHCP)
        0x00, 0x44,                         //       UDP dest port# (BOOTP_CLIENT-DHCP)
        0x00, 0x20,                         //       Datagram length (32 bytes)
        0x00, 0x00,                         //       Datagram checksum(unused) } } }

        // UDP Payload (32 bytes)
        0xA5, 0xC3, 0xA5, 0xC3, 0xA5, 0xC3, 0xA5, 0xC3,
        0xA5, 0xC3, 0xA5, 0xC3, 0xA5, 0xC3, 0xA5, 0xC3,
        0xA5, 0xC3, 0xA5, 0xC3, 0xA5, 0xC3, 0xA5, 0xC3,
        0xA5, 0xC3, 0xA5, 0xC3, 0xA5, 0xC3, 0xA5, 0xC3 };

    //------------------------------------------------------------------------
    // Here's a synthetic ARP packet.

    static const unsigned char aSyntheticArpPacket[] = {
                                            // EtherFrame {
        0xff, 0xff, 0xff, 0xff, 0xff, 0xff, //   Destination MAC address.
        0x52, 0x54, 0x00, 0x12, 0x34, 0x56, //   Source MAC address.
        0x08, 0x06,                         //   Protocol type. (ARP)
                                            //   ArpPacket {
        0x00, 0x01,                         //     Link layer protocol type (ETHERNET)
        0x80, 0x00,                         //     Protocol type (IPv4)
        0x06,                               //     Hardware address length
        0x04,                               //     Protocol address length
        0x00, 0x01,                         //     Sender operation (request)
        0x52, 0x54, 0x00, 0x12, 0x34, 0x56, //     Sender hardware address
        0x00, 0x00, 0x00, 0x00,             //     Sender protocol address
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, //     Target hardware address } }
        0x0a, 0x00, 0x02, 0x0f };           //     Target protocol address

};

#endif // _VsiEtherPacketGenerator_h
