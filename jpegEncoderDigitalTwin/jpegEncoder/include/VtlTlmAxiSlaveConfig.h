//============================================================================
// @(#) $Id: VtlTlmAxiSlaveConfig.h 1972 2021-05-20 10:17:03Z markma $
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

#ifndef _VtlTlmAxiSlaveConfig_h
#define _VtlTlmAxiSlaveConfig_h

#include "tlm.h"
#include "uvmc_xl_config.h"


//____________________________                                ________________
// class VtlTlmAxiSlaveConfig \______________________________/ johnS 5-23-2013
//
// This is an AXI slave transactor protocol specific extension to the
// TLM generic payload that can be used as an ignorable extension to the
// generic payload transactions used to configure AXI slave drivers via
// their TLM-2.0 target port.
//
// Specifically it can be used to specify VTL AXI slave driver configurations.
//
// This allows any HVL-side TLM-2.0 compliant initiator component to updating
// the static configuration of the VTL AXI slave transactor driver.
//
// This extension is ignorable as per the definition of 'ignorable extensions'
// in the TLM-2.0 LRM.
//
//----------------------------------------------------------------------------
// Static configurations are automatically passed via the generic
// payload in a separate transaction to the VTL slave driver proxy
//
// Static configuration data payload layout LSWs -> MSWs:
//     [ 8] PHASE_GRANULARITY_MODE
//     [ 8] ENABLED
//     [16] DATA_WIDTH_IN_BITS
//     [32] awvalid2bvalid_min
//     [32] awvalid2bvalid_max
//     [32] arvalid2rvalid_min
//     [32] arvalid2rvalid_max
//
// Sideband configuration data payload layout LSBs -> MSBs:
//     [32] AID - Xaction ID
//     [64] User data - auxiliary field for optional use of 64 bits of user data
//     [ 8] BURST_TYPE - AXI burst type
//     [ 4] CACHE_TYPE
//     [ 4] QOS_ID
//----------------------------------------------------------------------------

class VtlTlmAxiSlaveConfig : public uvmc::uvmc_xl_config {

  public:
    VtlTlmAxiSlaveConfig()
      : uvmc::uvmc_xl_config(
          ( 8*2 + 16 + 32*4) / 8,  // staticConfigNumBytes
          ( 32 + 64 + 8 + 4 + 4 ) / 8 ) // sidebandConfigNumBytes
    {
        setPhaseGranularityMode( BLOCKING_LT_MODE ); // Default mode.
    }

    // See comments about "phase granularity mode" above.
    enum PhaseGranularityMode {
        BLOCKING_LT_MODE,
        FOUR_PHASE_AT_MODE,
        SIX_PHASE_AT_MODE };

    //---------------------------------------------------------
    // Accessors

    // Static config 'set' accessors
    void setPhaseGranularityMode( PhaseGranularityMode phaseGranularityMode ) {
        set_static_config( (unsigned)phaseGranularityMode, 0, 8 ); }
    void setEnabled( bool enabled ) {
        set_static_config( (unsigned)enabled, 8, 8 ); }
    void setDataWidthInBits( unsigned dataWidthInBits ) {
        set_static_config( dataWidthInBits, 16, 16 ); }

    void setAwvalid2bvalid_min( unsigned awvalid2bvalid_min ) {
        set_static_config( awvalid2bvalid_min, 32, 32 ); }
    void setAwvalid2bvalid_max( unsigned awvalid2bvalid_max ) {
        set_static_config( awvalid2bvalid_max, 64, 32 ); }
    void setArvalid2rvalid_min( unsigned arvalid2rvalid_min ) {
        set_static_config( arvalid2rvalid_min, 96, 32 ); }
    void setArvalid2rvalid_max( unsigned arvalid2rvalid_max ) {
        set_static_config( arvalid2rvalid_max, 128, 32 ); }

    // Sideband config 'set' accessors
    void setAid( unsigned aid ) { set_sideband_config( aid, 0, 32 ); }
    void setUserData( uint64_t userData ) {
        set_sideband_config( (svBitVecVal)userData, 32, 32 );
        set_sideband_config( (svBitVecVal)(userData>>32), 64, 32 ); }
    void setBurstType( unsigned char burstType ) {
        set_sideband_config( burstType, 96, 8 ); }
    void setCacheType( unsigned char cacheType ) {
        set_sideband_config( cacheType, 104, 4 ); }
    void setQosId( unsigned char qosId ) {
        set_sideband_config( qosId, 108, 4 ); }

    // Configuration queries are always sent back via the return payload of
    // a static configuration update with identical layout.

    // Static config 'get' accessors
    PhaseGranularityMode getPhaseGranularityMode() const
        { return (PhaseGranularityMode)get_static_config( 0, 8 ); }
    bool getEnabled() const { return (bool)get_static_config( 8, 8 ); }
    unsigned getDataWidthInBits() const { return get_static_config( 16, 16 ); }

    unsigned getAwvalid2bvalid_min() const { return get_static_config(32, 32); }
    unsigned getAwvalid2bvalid_max() const { return get_static_config(64, 32); }
    unsigned getArvalid2rvalid_min() const { return get_static_config(96, 32); }
    unsigned getArvalid2rvalid_max() const { return get_static_config(128, 32); }

    // Sideband config 'get' accessors
    unsigned getAid() const { return get_sideband_config( 0, 32 ); }
    uint64_t getUserData() {
        uint64_t ret = get_sideband_config( 64, 32 );
        ret <<= 32; ret |= get_sideband_config( 32, 32 );
        return ret;
    }
    unsigned char getBurstType() const { return get_sideband_config( 96, 8 ); }
    unsigned char getCacheType() const { return get_sideband_config( 104, 4 ); }
    unsigned char getQosId() const { return get_sideband_config( 108, 4 ); }
};

#endif // _VtlTlmAxiSlaveConfig_h
