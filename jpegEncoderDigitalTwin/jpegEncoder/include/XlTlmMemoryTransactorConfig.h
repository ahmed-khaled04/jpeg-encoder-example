//============================================================================
// @(#) $Id: XlTlmMemoryTransactorConfig.h 1972 2021-05-20 10:17:03Z markma $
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


#ifndef _XlTlmMemoryTransactorConfig_h
#define _XlTlmMemoryTransactorConfig_h

#include "tlm.h"
#include "uvmc_xl_config.h"


//___________________________________                         ________________
// class XlTlmMemoryTransactorConfig \_______________________/ johnS 10-3-2012
//
// This is a memory transactor specific extension to the TLM generic
// payload that can be used as an ignorable extension to the generic payload
// transactions used by client input initiators.
//
// Specifically it can be used to specify and/or query the GMII ether packet
// transactor static configuration.
//
// This allows for optionally simultaneously updating the configuration
// when using the generic payload for its normal purpose which is to
// allow the memory transactor client to send transactions along the
// forward path.
//
// This extension is ignorable as per the definition of 'ignorable extensions'
// in the TLM-2.0 LRM. If not specified, configurations are not updated
// in the transactor - just the transmit character is sent.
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
//     All of these are read-only - can only be queried
//     [32] MEMORY_DEPTH_LOWER
//     [32] MEMORY_DEPTH_UPPER
//     [16] DATA_WIDTH
//     [16] BACK_DOOR_PAYLOAD_WIDTH
//     [ 1] ENABLE_FW_PIPELINING
//     [ 7] Padding
//
// Sideband configurations are things that can change frequently (i.e.
// w/ each transaction typically. So they are "piggy backed" with the
// TLM GP as an extension.
//
// Sideband configuration data payload layout LSWs -> MSWs:
//     <NOTE: For this transactor sideband configs are not used.>
//----------------------------------------------------------------------------

class XlTlmMemoryTransactorConfig : public uvmc::uvmc_xl_config {

  public:
    XlTlmMemoryTransactorConfig()
      : uvmc::uvmc_xl_config (
          2*sizeof(unsigned) +      // staticConfigNumBytes
          2*sizeof(unsigned short) +
          1,
          0 ) { }                   // sidebandConfigNumBytes (not used)

    //---------------------------------------------------------
    // Accessors

    // Configuration queries are always sent back via the return payload of
    // a static configuration update with identical layout.

    // Static config 'set' accessors
    void setMemoryDepth( unsigned long long memoryDepth ) {
        set_static_config( (unsigned)memoryDepth,        0, 32 );
        set_static_config( (unsigned)(memoryDepth>>32), 32, 32 ); }
    void setMemoryWidth( unsigned memoryWidth ) {
        set_static_config( memoryWidth, 64, 16 ); }
    void setBackDoorPayloadWidth( unsigned backDoorPayloadWidth ) {
        set_static_config( backDoorPayloadWidth, 80, 16 ); }

    // Static config 'get' accessors
    unsigned long long getMemoryDepth() const {
        return  (unsigned long long)get_static_config(  0, 32 ) +
               ((unsigned long long)get_static_config( 32, 32 ) << 32); }
    unsigned getMemoryWidth( ) const { return get_static_config( 64, 16 ); }
    unsigned getBackDoorPayloadWidth( ) const {
        return get_static_config( 80, 16 ); }
};

#endif // _XlTlmMemoryTransactorConfig_h
