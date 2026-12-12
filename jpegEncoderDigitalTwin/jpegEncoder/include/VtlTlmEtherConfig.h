//============================================================================
// @(#) $Id: VtlTlmEtherConfig.h 1807 2018-06-18 22:57:46Z jstickle $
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


#ifndef _VtlTlmEtherConfig_h
#define _VtlTlmEtherConfig_h

#include "tlm.h"
#include "uvmc_xl_config.h"

//_________________________                                    _______________
// class VtlTlmEtherConfig \__________________________________/ johnS 7-2-2019
//----------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Title: class VtlTlmEtherConfig: Ethernet transactor client API config extension
// ---------------------------------------------------------------------------

// -------------------------------------------------------------
// Topic: Customizing class uvmc_xl_config for ether configuration
// -------------------------------------------------------------
//
// The ~class VtlTlmEtherConfig~ is a ethernet protocol specific _configuration
// extension_ to the TLM generic payload that can be used as an ignorable
// extension to the generic payload transactions used by ethernet transactor
// model initiators. This class derives from ~class uvmc_xl_config~ which
// ultimately derives from ~class tlm_extension~ from the SystemC TLM-2.0
// standard.
//
// Specifically it can be used to specify VTL ethernet transactor
// configurations and to allow ~config query~ and ~config update~ operations
// on those configurations.
//
// This allows for optionally simultaneously updating the configuration when
// using the generic payload for its normal purpose which is to allow the
// transactor client to send WRITE or READ transactions along the forward path.
//
// For more extensive documentation on the VTL ethernet transactor on which
// this ~class VtlTlmEtherConfig~ and associated ~class VtlTlmEtherDriver~ are
// based please see the user guide (ref [3]) at
// ~$VELOCE_XACTOR_HOME/ethernet/docs/veloce_tl_ethernet_user.pdf~.
//
// This extension is ignorable as per the definition of _ignorable extensions_
// in the TLM-2.0 LRM (ref [2]). If not specified, configurations are not
// updated in the transactor - just the bus transaction is sent.
//
// So, it is possible to send a transaction to the target socket in
// 4 modes:
//
// - Send a mainstream GP transaction only (no configuration info)
// - Send a transaction + *sideband configuration* update, by specifying
//   a config extension piggy-backed on a non-empty mainstream TLM GP
// - *Update* the ~static configuration only~, by specifying extension and
//   indicating *numBytes=0, is_write()* in TLM GP (all other fields of the
//   TLM GP are unused in this mode)
// - *Query* the ~static configuration only~, by specifying extension and
//   indicating *numBytes=0, is_read()* in the TLM GP (all other fields of the
//   TLM GP are unused in this mode)
//
// For ~static config upate~ operations the new values of config items will be
// propgated from the initiator to the target.
//
// For ~static config query~ operations the current values of the config items
// on the target side are queried (i.e. read) by the initiator.
//
// For example an ethernet transactor IP model's API might allow specification
// of multiple parameters related to the transactions and/or transactor
// register configurations all of which must received over the UVM-Connect'ed
// TLM-2 socket via the TLM GP in any of the 4 modes shown above.
//
// If there is no corresponding pre-defined TLM GP field for a given ethernet
// parameter (such as address, command, data, byte enables) then it is passed
// in a special way via TLM GP extensions as either a ~static configuration~
// or a ~sideband configuration~. The next section explains more about this
// in detail.
//
// -------------------------------------------------------------
// Topic: Ethernet configuration field definitions
// -------------------------------------------------------------
//
// The following tables show our ethernet target IP's API parameters and how
// they map directly to TLM GP fields or indirectly to config extension
// fields. See the VTL ~vtl_eth_sysc_intf.hxx~ header file for more details
// about these parameters.
//
// | ------------------------------------
// | Ethernet static configuration options (calls to update_configuration())
// |          NOTE: All of these are part of a "static config (GP ext)" ---+
// |                default value ----------------+                        |
// |          NOTE: Actual # relevant bits shown  |                       /
// |                next to data type -------+    |                      /
// |                                         |    |                     /
// |                                         V    V                    L
// | config_buffer_frame_depth     uint32_t [32] [0] # frames to buffer
// | config_timeout_cycle_count    uint32_t [32] [0] # idle cycles to timeout
// | TX_BUFFER_MAX_BYTES           uint16_t [16] [ETH_PACKET_MAX_BYTES]
// | RX_BUFFER_MAX_BYTES           uint16_t [16] [ETH_PACKET_MAX_BYTES]
// | config_scheduling_enable      svBit    [1]  [0] config scheduling enable
// | config_streaming_enable       svBit    [1]  [0] config streaming enable
// | config_buffering_enable       svBit    [1]  [0] config buffering enable
//
// Static configurations are automatically passed via the generic payload as
// a ~separate dedicated transaction~ from the initiator to transactor IP
// target whenever the conduit automatically detects they have changed on the
// initiator side.
//
// Sideband configurations are things that can change frequently (i.e. with
// each transaction typically). So they are "piggy backed" with each
// TLM GP transaction as an extension.
//
// | ------------------------------------
// | Ethernet sideband configuration items
// |          NOTE: All of these are part of a "sideband config (GP ext)" ---+
// |                default value ----------------+                          |
// |          NOTE: Actual # relevant bits shown  |                         /
// |                next to data type -------+    |                        /
// |                                         |    |                       /
// |                                         V    V                      L
// | isControlFrame                svBit    [1]  [0] # Indicate control frame
// | isDataFrame                   svBit    [1]  [0] # Indicate data frame
//
// NOTE: For sideband configurations, if there is no sideband extension
// specified at all, is assumed to be the default implied ~isTypeFrame~ as per
// the VTL API specification. In other words, this is the most common usage,
// i.e. for Ethernet II frames transmitted to VTL API as type frames. Control
// frames and data frames are less common and therefore indicated with sideband
// configs that piggy back on top of the TLM GP of the frame payload itself.
//
// -------------------------------------------------------------
// Group: class VtlTlmEtherConfig (SC-side definition)
// -------------------------------------------------------------
//
// Now that we've decided the width of each register field and which
// fields should be included as part of the static configuration vs. the
// sideband configuration, we can define the *class VtlTlmEtherConfig* itself
// as an extension of reusable *class uvmc_xl_config*.
//----------------------------------------------------------------------------

// (begin inline source)

class VtlTlmEtherConfig : public uvmc::uvmc_xl_config {

// (end inline source)

  public:

    // -------------------------------------------------------------
    // Method: ::VtlTlmEtherConfig()
    //
    // And, in the definition of its constructor we can specify the total
    // number of bytes taken up by the static config and that taken up
    // by the sideband config ...

    // (begin inline source)

    VtlTlmEtherConfig()
      : uvmc::uvmc_xl_config(
          ( 32*2 + 16*2 + 8*1 ) / 8,  // staticConfigNumBytes
          ( 8*1 ) / 8 )               // sidebandConfigNumBytes
    { }
    // (end inline source)

    //---------------------------------------------------------
    // Accessors

    // -------------------------------------------------------------
    // Method: ::setDefaults()
    //
    // This method can be used to explicitly specify default values for all
    // static and sideband config fields if desired. This was specifically
    // not done in the constructor to allow for situations where a config
    // object is created but has its payload storage is set up externally.
    // In that case we avoid the wasted overhead of setting up default
    // values by not having this operation in the constructor itself.

    // (begin inline source)

    void setDefaults() {
        // Set up default values in this transactor's static configuration.
        // For TLM XRTL transactors, these values are normally queried from
        // the HDL side.
        setBufferFrameDepth( 0 );
        setTimeoutCycleCount( 0 );
        setTxBufferMaxBytes( 2048 );
        setRxBufferMaxBytes( 2048 );

        setEnableScheduling( 0 );
        setEnableStreaming( 0 );
        setEnableBuffering( 0 );
    }
    // (end inline source)

    // -------------------------------------------------------------
    // Topic: Ethernet configuration parameter field accessors
    //
    // OK, now our *class VtlTlmEtherConfig* will need special accessors to
    // access the individual fields to ~set~ and ~get~ individual register
    // field values. Each of these accessors can use the underlying
    // ~::set_static_config(), ::get_static_config(), ::set_sideband_config()~,
    // and ~::get_sideband_config()~ accessors of base *class uvmc_xl_config*.
    //
    // The ~::set_*()~ base class accessor functions each take value, 
    // starting bit, and field width values as follows,
    //
    // | void uvmc_xl_config::set_static_config(
    // |     unsigned value, unsigned i, unsigned w );
    // |
    // | void uvmc_xl_config::set_sideband_config(
    // |     unsigned value, unsigned i, unsigned w )
    //
    // The ~::get_*()~ base class accessor functions each take starting bit,
    // and field width and return values as follows,
    //
    // | unsigned uvmc_xl_config::get_static_config(
    // |     unsigned i, unsigned w ) const
    // |
    // | unsigned uvmc_xl_config::get_sideband_config(
    // |     unsigned i, unsigned w ) const
    //
    // NOTE: These are modeled after SV 1800 DPI utility functions,
    // ~svPutPartselBit()~ and ~svGetPartselBit()~. Each value can have a
    // width up to, but not exceeding 32 bits. Larger widths will need
    // to be represented with multiple fields. Doing it this way facilitates
    // dovetailing UVM-Connect TLM fabric with DPI based APIs.
    //
    // OK, here then are the specific accessors for our *class VtlTlmEtherConfig*,
    // -------------------------------------------------------------

    // (begin inline source)

    // Static config 'set' accessors
    void setBufferFrameDepth( unsigned depth ) {
        set_static_config( depth, 0, 32 ); }
    void setTimeoutCycleCount( unsigned count ) {
        set_static_config( count, 32, 32 ); }
    void setTxBufferMaxBytes( unsigned maxBytes ) {
        set_static_config( maxBytes, 64, 16 ); }
    void setRxBufferMaxBytes( unsigned maxBytes ) {
        set_static_config( maxBytes, 80, 16 ); }

    void setEnableScheduling( svBit enable ) {
        set_static_config( enable, 96, 1 ); }
    void setEnableStreaming( svBit enable ) {
        set_static_config( enable, 97, 1 ); }
    void setEnableBuffering( svBit enable ) {
        set_static_config( enable, 98, 1 ); }

    // Static config 'get' accessors
    unsigned getBufferFrameDepth() const {
        return get_static_config( 0, 32 ); }
    unsigned getTimeoutCycleCount() const {
        return get_static_config( 32, 32 ); }
    unsigned getTxBufferMaxBytes() const {
        return get_static_config( 64, 16 ); }
    unsigned getRxBufferMaxBytes( ) const {
        return get_static_config( 80, 16 );  }

    svBit getEnableScheduling( ) const {
        return get_static_config( 96, 1 );  }
    svBit getEnableStreaming( ) const {
        return get_static_config( 97, 1 );  }
    svBit getEnableBuffering( ) const {
        return get_static_config( 98, 1 );  }

    // Sideband config 'set' accessors
    void setIsControlFrame( svBit enable ) {
        set_sideband_config( enable, 0, 1 ); }
    void setIsDataFrame( svBit enable ) {
        set_sideband_config( enable, 1, 1 ); }

    // Sideband config 'get' accessors
    svBit isControlFrame() {
        return get_sideband_config( 0, 1 ); }
    svBit isDataFrame() {
        return get_sideband_config( 1, 1 ); }

    // (end inline source)
};

#endif // _VtlTlmEtherConfig_h
