//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiEthTlmMonitor_h_
#define _VsiEthTlmMonitor_h_

#include "VsiTlmMonitor.h"
#include "XlEtherPacketSnooper.h"
#include "XlTlmMonitorConfig.h"
#include "stdint.h"
#include "VsiEthMonitor.h"

using namespace XlEtherPacketSnooper;
using XlEtherPacketSnooper::EtherPacket;
using XlVip::PayloadPrinter;

#define ETH_IPV4_HEADER_LEN        20
#define ETH_IPV4_TCP_HEADER_LEN    20
#define ETH_IPV4_UDP_HEADER_LEN    8
#define ETH_IPV4_IGMP_HEADER_LEN    8
#define ETH_IGMP_QUERIER_MAC_ADDRESS "00:00:00:00:00:01"

//_____________________                                        _______________
// class VsiEthTlmMonitor \______________________________________/ markma 10Aug22
//
// This is a GMII ethernet protocol-specific SystemC TLM-2.0 subscriber to a
// canonical monitor conduit analysis component. It knows how to interpret the
// generic payload-style monitor record transaction specifically from
// monitored data packed by a PacketMonitor HDL-side transactor or
// SV-UVM driver.
//
// It extracts the Ethernet payload from the captured transaction that's fed
// into the analysis component, and updates the VSI database signal values and 
// time stamps accordingly to be printed out using specific commands from 
// the VSI Simulation control.
//----------------------------------------------------------------------------


class VsiEthTlmMonitor: public VsiTlmMonitor
{
  private:

    // Protocol logger instance
    VsiEthMonitor *_ethMonitor;

  public:
    const PayloadPrinter *dPayloadPrinter;
    VsiEthTlmMonitor(sc_module_name name);
    ~VsiEthTlmMonitor();

    void write(const tlm::tlm_generic_payload &trans) override;
    void enableLogging(bool enable) override;
    void enableSnooping(bool enable);
};

#endif // _VsiEthTlmMonitor_h_