//============================================================================
// @(#) $Id: XlTlmWbMasterConfig.h 1972 2021-05-20 10:17:03Z markma $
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


#ifndef _XlTlmWbMasterConfig_h
#define _XlTlmWbMasterConfig_h

#include "tlm.h"
#include "uvmc_xl_config.h"


//___________________________                                _________________
// class XlTlmWbMasterConfig \______________________________/ johnS 11-22-2011
//
// This is a Wishbone master transactor protocol specific extension to the
// TLM generic payload that can be used as an ignorable extension to the
// generic payload transactions used by Wishbone master initiators.
//
// Specifically it can be used to specify Wishbone master transactor
// configurations.
//
// This allows for optionally simultaneously updating the configuration
// when using the generic payload for its normal purpose which is to
// allow the Wishbone master client to send transactions along the
// forward path.
//
// This extension is ignorable as per the definition of 'ignorable extensions'
// in the TLM-2.0 LRM. If not specified, configurations are not updated
// in the transactor - just the bus transaction is sent.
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
// payload in a separate transaction to the opposite endpoint.
// The target distinguishes static configuration update
// transactions from a normal mainstream transaction initiation if
// numBytes == 0.
//
// Sideband configurations are things that can change frequently (i.e.
// w/ each transaction typically. So they are "piggy backed" with the
// TLM GP as an extension.
//
// Static configuration data payload layout LSWs -> MSWs:
//     [16] DATA_WIDTH
//     [16] ADDR_WIDTH
//     [16] GRANULARITY
//     [16] TAG_WIDTH
//
// For the WbMasterTransactor, static configuration is read-only.
// It can be queried but all parameters are only statically configured
// on the HDL side.
//
// Sideband configuration data payload layout LSBs -> MSBs:
//     [ 1] isLockEnabled
//     [15] pad
//     [16] lowerMasterNumWaitsBound
//     [16] upperMasterNumWaitsBound
//     [TAG_WIDTH] tgc
//     [TAG_WIDTH] tga
//     [TAG_WIDTH] tgd
//----------------------------------------------------------------------------

template< const int TAG_WIDTH=8 >
class XlTlmWbMasterConfig : public uvmc::uvmc_xl_config {

  public:
    XlTlmWbMasterConfig()
      : uvmc::uvmc_xl_config(
          ( 16*4 ) / 8,                    // staticConfigNumBytes
          ( 16*3 + TAG_WIDTH*3 ) / 8 ) { } // sidebandConfigNumBytes

    //---------------------------------------------------------
    // Accessors

    void setDataWidth( unsigned dataWidth ) {
        set_static_config( dataWidth, 0, 16 ); }
    void setAddrWidth( unsigned addrWidth ) {
        set_static_config( addrWidth, 16, 16 ); }
    void setGranularity( unsigned granularity ) {
        set_static_config( granularity, 32, 16 ); }
    void setTagWidth( unsigned tagWidth ) {
        set_static_config( tagWidth, 48, 16 ); }

    void setIsLockEnabled( unsigned isLockEnabled ) {
        set_sideband_config( isLockEnabled, 0, 1 ); }

    void setLowerMasterNumWaitsBound( unsigned lowerMasterNumWaitsBound ) {
        set_sideband_config( lowerMasterNumWaitsBound, 16, 16 ); }

    void setUpperMasterNumWaitsBound( unsigned upperMasterNumWaitsBound ) {
        set_sideband_config( upperMasterNumWaitsBound, 32, 16 ); }

    void setTgc( unsigned tgc ) { set_sideband_config( tgc, 48, TAG_WIDTH ); }

    void setTga( unsigned tga ) {
        set_sideband_config( tga, 48+TAG_WIDTH, TAG_WIDTH ); }

    void setTgd( unsigned tgd ) {
        set_sideband_config( tgd, 48+TAG_WIDTH*2, TAG_WIDTH ); }

    // Configuration queries are always sent back via the return payload of
    // a static configuration update with identical layout.

    unsigned getDataWidth() const   { return get_static_config(  0, 16 ); }
    unsigned getAddrWidth() const   { return get_static_config( 16, 16 ); }
    unsigned getGranularity() const { return get_static_config( 32, 16 ); }
    unsigned getTagWidth() const    { return get_static_config( 48, 16 ); }

    unsigned getIsLockEnabled() const { return get_sideband_config( 0, 1 ); }
    unsigned getLowerMasterNumWaitsBound() const {
        return get_sideband_config( 16, 16 ); }
    unsigned getUpperMasterNumWaitsBound() const {
        return get_sideband_config( 32, 16 ); }
    unsigned getTga() const {
        return get_sideband_config( 48+TAG_WIDTH, TAG_WIDTH ); }
};

#endif // _XlTlmWbMasterConfig_h
