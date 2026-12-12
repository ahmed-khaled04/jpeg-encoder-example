//============================================================================
// @(#) $Id: VtlTlmAxiMasterConfig.h 1972 2021-05-20 10:17:03Z markma $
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


#ifndef _VtlTlmAxiMasterConfig_h
#define _VtlTlmAxiMasterConfig_h

#include "tlm.h"
#include "uvmc_xl_config.h"

#ifdef VTL_AXI_V1_VERSION
#include "AXI_types.hxx" // WARNING: VTL AXI V1 APIs are now obsolete !
#else
#include "axi_types.hxx"
#endif


//_____________________________                                _______________
// class VtlTlmAxiMasterConfig \______________________________/ johnS 1-2-2013
//
// This is a AXI master transactor protocol specific extension to the
// TLM generic payload that can be used as an ignorable extension to the
// generic payload transactions used by AXI master initiators.
//
// Specifically it can be used to specify AXI master transactor
// configurations.
//
// This allows for optionally simultaneously updating the configuration
// when using the generic payload for its normal purpose which is to
// allow the AXI master client to send transactions along the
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
//----------------------------------------------------------------------------
// VTL AXIMaster API arguments are received over the socket
// via the TLM generic payload in several ways.
//
// If there is no corresponding TLM GP parameter for a given VTL AXI
// parameter then it is passed in a special way via TLM GP extensions
// as either a "static" configuration or a "sideband" configuration.
// (See paragraphs below which explain this.)
//
// The following table shows VTL AXIMaster API arguments and how they map
// to TLM generic payload args or static or sideband configurations.
//
//  VTL AXI param  Data type      What it is     TLM GP parameter
//  -------------  ---------      ----------     ----------------
//  addr           uint_64t       address        address
//  size           axi_size_e     beat size      streaming width
//  burst          axi_burst_e    burst type     sideband config (GP extension)
//  lock           axi_lock_e     lock type      static config (GP extension)
//  cache          axi_cache_e    cache type     static config (GP extension)
//  prot           axi_prot_e     prot type      static config (GP extension)
//  id             unsigned       AID            sideband config (GP extension)
//  burst_length   unsigned       burst length   data_length
//  data_words     svBitVecVal[]  payload        data_ptr
//  write_strobes  svBitVecVal[]  byte enables   byte_enables
//  resp           axi_response_e response       status response
//  auser_resp     svBitVecVal[]                 unsupported for now
//
//----------------------------------------------------------------------------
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
//     [16] DATA_WIDTH - READ ONLY
//     [16] ADDR_WIDTH - READ ONLY
//     [ 8] LOCK_TYPE
//     [ 8] (RESERVED)
//     [ 8] PROT_TYPE
//
// Sideband configurations are things that can change frequently (i.e.
// w/ each transaction typically. So they are "piggy backed" with the
// TLM GP as an extension.
//
// Sideband configuration data payload layout LSBs -> MSBs:
//     [32] AID - Xaction ID
//     [64] User data - auxiliary field for optional use of 64 bits of user data
//     [ 8] BURST_TYPE
//     [ 4] CACHE_TYPE
//     [ 4] QOS_ID
//----------------------------------------------------------------------------

class VtlTlmAxiMasterConfig : public uvmc::uvmc_xl_config {

  public:
    VtlTlmAxiMasterConfig()
      : uvmc::uvmc_xl_config(
          ( 16*2 + 8*3 ) / 8,                         // staticConfigNumBytes
          ( 32*1 + 64*1 + 8*1 + 4*1 + 4*1 ) / 8 ) { } // sidebandConfigNumBytes

    //---------------------------------------------------------
    // Accessors

    // Static config 'set' accessors
    void setDataWidth( unsigned dataWidth ) {
        set_static_config( dataWidth, 0, 16 ); }
    void setAddrWidth( unsigned addrWidth ) {
        set_static_config( addrWidth, 16, 16 ); }

    void setLockType( axi_lock_e lockType ) {
        set_static_config( (unsigned)lockType, 32, 8 ); }
    void setProtType( axi_prot_e protType ) {
        set_static_config( (unsigned)protType, 48, 8 ); }

    // Sideband config 'set' accessors
    void setAid( unsigned aid ) { set_sideband_config( aid, 0, 32 ); }
    void setUserData( uint64_t userData ) {
        set_sideband_config( (svBitVecVal)userData, 32, 32 );
        set_sideband_config( (svBitVecVal)(userData>>32), 64, 32 ); }
    void setBurstType( axi_burst_e burstType ) {
        set_sideband_config( (unsigned)burstType, 96, 8 ); }
    void setCacheType( axi_cache_e cacheType ) {
        set_sideband_config( (unsigned)cacheType, 104, 4 ); }
    void setQosId( unsigned qosId ) {
        set_sideband_config( qosId, 108, 4 ); }

    // Configuration queries are always sent back via the return payload of
    // a static configuration update with identical layout.

    // Static config 'get' accessors
    unsigned getDataWidth() const   { return get_static_config(  0, 16 ); }
    unsigned getAddrWidth() const   { return get_static_config( 16, 16 ); }

    axi_lock_e  getLockType() const{
        return (axi_lock_e)get_static_config( 32, 8 ); }
    axi_prot_e getProtType() const{
        return (axi_prot_e)get_static_config( 48, 8 ); }

    // Sideband config 'get' accessors
    unsigned getAid() const { return get_sideband_config( 0, 32 ); }
    uint64_t getUserData() {
        uint64_t ret = get_sideband_config( 64, 32 ); 
        ret <<= 32; ret |= get_sideband_config( 32, 32 );
        return ret;
    }
    axi_burst_e getBurstType() const {
        return (axi_burst_e)get_sideband_config( 96, 8 ); }
    axi_cache_e getCacheType() const {
        return (axi_cache_e)get_sideband_config( 104, 4 ); }
    unsigned getQosId() const {
        return get_sideband_config( 108, 4 ); }
};

#endif // _VtlTlmAxiMasterConfig_h
