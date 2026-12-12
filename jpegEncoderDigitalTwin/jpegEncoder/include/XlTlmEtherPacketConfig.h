//============================================================================
// @(#) $Id: XlTlmEtherPacketConfig.h 1972 2021-05-20 10:17:03Z markma $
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
// be copied, distributed, or otherwise disclosed outside of the Customer’s //
// facilities without the express written permission of SISW, and may not   //
// be used in any way not expressly authorized by SISW.                     //
//--------------------------------------------------------------------------//


#ifndef _XlTlmEtherPacketConfig_h
#define _XlTlmEtherPacketConfig_h

#include "tlm.h"
#include "uvmc_xl_config.h"


//______________________________                              ________________
// class XlTlmEtherPacketConfig \____________________________/ johnS 8-31-2012
//
// This is a GMII ether packet transactor specific extension to the TLM generic
// payload that can be used as an ignorable extension to the generic payload
// transactions used by GMII ether packet driver initiators.
//
// Specifically it can be used to specify and/or query the GMII ether packet
// transactor static configuration.
//
// This allows for optionally simultaneously updating the configuration
// when using the generic payload for its normal purpose which is to
// allow the GMII client client to send transactions along the forward path.
//
// This extension is ignorable as per the definition of 'ignorable extensions'
// in the TLM-2.0 LRM. If not specified, configurations are not updated
// in the transactor - just the TX packet is sent.
//
// So, it is possible to send a transaction to the target conduit in
// 4 modes:
//
// - Send a mainstream GP transaction only
// - Send a transaction + "sideband" confuration update
//   - by specifying extension piggy-backed on a non-empty mainstream GP
// - Update the "static" configuration only - by specifying extension and
//   indicating numBytes=0, is_write() in GP (otherwise GP unused)
// - Query the "static" configuration (by specifying extension and
//   indicating numBytes=0, is_read() in the GP)
//
// Static configurations are automatically passed via the generic
// payload in a separate transaction to the HDL side whenever the
// conduit automatically detects they have changed on the HVL side.
// The for "direct-connect" TLM compliant XRTL transactors, the
// export "DPI-C" XlTlmTargetConduitNbTransportFw() function in
// the transactor itself distinguishes static configuration update
// transactions from a normal mainstream transaction initiation if
// numBytes == 0.
//
// Static configuration data payload layout LSWs -> MSWs:
//     TX_BUFFER_MAX_BYTES [16] - Read-only - can only be queried
//     RX_BUFFER_MAX_BYTES [16] - Read-only - can only be queried
//
// Sideband configurations are things that can change frequently (i.e.
// w/ each transaction typically. So they are "piggy backed" with the
// TLM GP as an extension.
//
// Sideband configuration data payload layout LSWs -> MSWs:
//     <NOTE: For this transactor sideband configs are not used.>
//----------------------------------------------------------------------------

class XlTlmEtherPacketConfig : public uvmc::uvmc_xl_config {

  public:

    XlTlmEtherPacketConfig()
      : uvmc::uvmc_xl_config (
          2*sizeof(unsigned short), // staticConfigNumBytes
          0 ) { }                   // sidebandConfigNumBytes (not used)

    //---------------------------------------------------------
    // Accessors

    // Configuration queries are always sent back via the return payload of
    // a static configuration update with identical layout.

    unsigned getTxBufferMaxBytes() const { return get_static_config( 0, 16 ); }
    unsigned getRxBufferMaxBytes( ) const { return get_static_config( 16, 16 ); } 

    // Static config 'set' accessors
    void setTxBufferMaxBytes( unsigned maxBytes ) {
        set_static_config( maxBytes, 0, 16 ); }
    void setRxBufferMaxBytes( unsigned maxBytes ) {
        set_static_config( maxBytes, 16, 16 ); }

};

#endif // _XlTlmEtherPacketConfig_h
