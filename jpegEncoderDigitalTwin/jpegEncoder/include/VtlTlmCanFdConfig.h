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


#ifndef _VtlTlmCanFdConfig_h
#define _VtlTlmCanFdConfig_h

#include "tlm.h"
#include "uvmc_xl_config.h"


//_________________________                                     ______________
// class VtlTlmCanFdConfig \___________________________________/ markma Nov-24
//----------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Title: class VtlTlmCanFdConfig: CANFD transactor client API config extension
// ---------------------------------------------------------------------------

// -------------------------------------------------------------
// Topic: Customizing class uvmc_xl_config for CANFD configuration
// -------------------------------------------------------------
//
// The ~class VtlTlmCanFdConfig~ is a CANFD protocol specific _configuration
// extension_ to the TLM generic payload that can be used as an ignorable
// extension to the generic payload transactions used by CANFD controller
// transactor model initiators. This class derives from ~class uvmc_xl_config~
// which ultimately derives from ~class tlm_extension~ from the SystemC TLM-2.0
// standard.
//
// Specifically it can be used to specify VTL CANFD transactor configurations
// and to allow ~config query~ and ~config update~ operations on those
// configurations.
//
// This allows for optionally simultaneously updating the configuration when
// using the generic payload for its normal purpose which is to allow the CANFD
// controller transactor client to send WRITE or READ transactions along the
// forward path.
//
// For more extensive documentation on the VTL CANFD transactor on which this
// ~class VtlTlmCanFdConfig~ and associated ~class VtlTlmCanFdBridge~ are based
// please see the user guide at
// ~$VELOCE_XACTOR_HOME/can/docs/veloce_tl_can_user.pdf~.
//
// This extension is ignorable as per the definition of _ignorable extensions_
// in the TLM-2.0 LRM. If not specified, configurations are not updated
// in the transactor - just the bus transaction is sent.
//
// So, it is possible to send a transaction to the target conduit in
// 4 modes:
//
// - Send a mainstream GP transaction only
// - Send a transaction + *sideband configuration* update, by specifying
//   a config extension piggy-backed on a non-empty mainstream TLM GP
// - *Update* the ~static configuration only~, by specifying extension and
//   indicating *numBytes=0, is_write()* in TLM GP (all other fields of the
//   TLM GP are unused in this mode)
// - *Query* the ~static configuration only~, by specifying extension and
//   indicating *numBytes=0, is_read()* in the TLM GP (all other fields of the
//   TLM GP are unused in this mode)
//
// For ~static config upate~ operations the new values of the register fields
// will be propagated from the initiator to the target.
//
// For ~static config query~ operations the current values of the register
// fields on the target side queried (i.e. read) by the initiator.
//
// For example a CANFD transactor IP model's API might allow specification
// of multiple parameters related to the transactions and/or transactor
// register configurations all of which must received over the UVM-Connect'ed
// TLM-2 socket via the TLM GP in any of the 4 modes shown above.
//
// If there is no corresponding pre-defined TLM GP field for a given CANFD
// parameter (such as address, command, data, byte enables) then it is passed
// in a special way via TLM GP extensions as either a ~static configuration~
// or a ~sideband configuration~. The next section explains more about this
// in detail.
//
// -------------------------------------------------------------
// Topic: CANFD configuration field definitions
// -------------------------------------------------------------
//
// The following tables show our CANFD target IP's API parameters and how
// they map directly to TLM GP fields or indirectly to config extension
// fields. See the VTL ~CANFDSys.hxx~ header file fo more details about
// these parameters.
//
// The first table shows "workhorse" transaction parameters that are
// sent/received with each VTL CANFD _put data frame_ and _get data frame_
// operation,
//
// | ------------------------------------
// | CANFD sideband config options (calls to put/get_data_frame())
// |    NOTE: Actual # relevant bits shown next
// |          to data type ---+
// |                          |
// |                          V
// |
// | frame params   Data type     What it is        TLM GP parameter
// | ---------      ---------     ----------        ----------------
// |
// | frame_extd_
// |   message_id   uint32_t [18] 18 bit extd id    sideband config (GP payload)
// |
// | frame_base_    uint16_t [11] 11 bit base id    sideband config (GP payload)
// |   message_id
// |
// | data_length    uint8_t  [4]  data length       sideband config (GP payload)
// |
// | frame_type     svBit    [1]  remote vs data    sideband config (GP paylaod)
// |
// | frame_msg_
// |   id_type      svBit    [1]  extd vs base-only sideband config (GP payload)
// |
// | frame_edl_     svBit    [1]  extd data length  sideband config (GP payload)
// |   type                       (frame is CANFD)
// |
// | frame_brs_     svBit    [1]  bit rate switch   sideband config (GP payload)
// |   type
// |
// | (padding)               [4]  padding of sideband config to byte alignment
//
// In particular the put/get data frame arguments above, while contained
// in a sideband configuration object, are actually transmitted and received
// wholly via the TLM GP data payload argument. For this, special usage,
// we can flexibly set the sideband configuration data array to point directly
// to the TLM GP data payload pointer to pick off the fields that are to be
// ~set~ or ~get~ as needed.
//
// The second table shows additional parameters that are passed into the
// CANFD transactor's _update configuration_ operation and some of the other
// config options such as overload frame count, error injection config,
// debug mode, and querying of error counters. These are all transmitted
// or queried via "static configurations".
//
// | ------------------------------------
// | CANFD static configuration options (calls to update_configuration())
// |          NOTE: All of these are part of a "static config (GP ext)" --+
// |          NOTE: Actual # relevant bits shown next                     |
// |                to data type -----+                                  /
// |                                  |                                 /
// |                                  V                                L
// | base_msg_id            uint16_t [11]  11 bit base ID
// | base_msg_id_
// |   accept_mask          uint16_t [11]  11 bit mask
// |
// | extd_msg_id            uint32_t [18]  18 bit extended ID
// | extd_msg_id_
// |   accept_mask          uint32_t [18]  18 bit mask
// |
// | remote_frame_
// |   resp_timer           uint32_t [32]  timeout for remote frame response
// |
// | bus_recovery_timer     uint32_t [32]  timeout for bus recovery after error
// |
// | retry_frame_timer      uint32_t [32]  timeout for frame retry after error
// |
// | clock_out_mode         svBit    [1]   clock mode pin
// |
// | rtr                    svBit    [1]   remote vs data frame
// | rtr_mask               svBit    [1]   mask
// |
// | nbt_sampling_mod       svBit    [1]   sampling mode
// | dbt_sampling_mod       svBit    [1]   sampling mode
// |
// | bundling_en            svBit    [1]   enabling/disable frame bundling
// |
// | enble_OR_mask_impl     svBit    [1]   mask operation select
// |
// | (padding)                       [1]   padding to byte alignment
// |
// | nbt_
// |   baud_rate_prescaler  uint8_t  [6]   nominal baud rate prescaler quantum
// | dbt_
// |   baud_rate_prescaler  uint8_t  [6]   data baud rate prescaler quantum
// |
// | nbt_jump_width         uint8_t  [2]   nominal max quanta to extend/shorten bit time
// | dbt_jump_width         uint8_t  [2]   data max quanta to extend/shorten bit time
// |
// | nbt_
// |   prop_segment_plus_   uint8_t  [4]   nominal max quanta to extend/shorten bit time
// |   phase1_buff          uint8_t  [3]   prop+phase1 time segment
// | dbt_
// |   prop_segment_plus_   uint8_t  [4]   data max quanta to extend/shorten bit time
// |   phase1_buff          uint8_t  [3]   prop+phase1 time segment
// |
// | nbt_phase2_buff        uint8_t  [3]   nominal phase2 time segment
// | dbt_phase2_buff        uint8_t  [3]   data phase2 time segment
// |
// | err_warn_limit_cnt     uint8_t  [8]   error warning limit
// |
// | pkt_retry_count        uint8_t  [4]   packet retry count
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
// -------------------------------------------------------------
// Group: class VtlTlmCanFdConfig (SC-side definition)
// -------------------------------------------------------------
//
// Now that we've decided the width of each register field and which
// fields should be included as part of the static configuration vs. the
// sideband configuration, we can define the *class VtlTlmCanFdConfig* itself
// as an extension of reusable *class uvmc_xl_config*.
//----------------------------------------------------------------------------

// (begin inline source)

class VtlTlmCanFdConfig : public uvmc::uvmc_xl_config {

// (end inline source)

  public:

    // -------------------------------------------------------------
    // Method: ::VtlTlmCanFdConfig()
    //
    // And, in the definition of its constructor we can specify the total
    // number of bytes taken up by the static config and that taken up
    // by the sideband config ...

    // (begin inline source)

    VtlTlmCanFdConfig()
      : uvmc::uvmc_xl_config(
          ( 16*2 + 32*5 + 8*1 + 8*12) / 8,  // staticConfigNumBytes
          ( 32*1 + 16*1 + 8*1 + 8*1) / 8 )  // sidebandConfigNumBytes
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
        memset( get_raw_sideband_config(), 0, get_sideband_config_num_bytes() );
        memset( get_raw_static_config(), 0, get_static_config_num_bytes() );

        // Set up default values in this transactor's static configuration.
        // For TLM XRTL transactors, these values are normally queried from
        // the HDL side.
        setBaseMsgId( 1 );
        setBaseMsgIdAcceptMask( 0 );
        setExtdMsgId( 0 );
        setExtdMsgIdAcceptMask( 0 );
        setBundlingEn( 0 );

        setClockOutMode(1);
        setRtr(1);
        setRtrMask(0);

        setNbtBaudRate(0);
        setNbtJumpWidth(0x00000004);
        setNbtPropPlusPhase1(19);
        setNbtPhase2(10);
        setNbtSamplingMod(0);

        setDbtBaudRate(0);
        setDbtJumpWidth(3);
        setDbtPropPlusPhase1(3);
        setDbtPhase2(2);
        setDbtSamplingMod(0);

        setErrWarnLimitCount(0);
        setPktRetryCount(5);
        setRemoteFrameRespTimer(0);
        setBusRecoveryTimer(0);
        setRetryFrameTimer(0);

        // Set up default values in this transactor's sideband configuration.
        setFrameType( 0 );         // Default to data frame vs. remote frame
        setFrameMsgIdType( 0 );    // Default to Base ID only vs. Extd ID

        setFrameEdlType( 1 );      // Default to set frame to CAN-FD format.
        setFrameBrsType( 1 );      // Default to transmit entire frame at
                                   // the nominal bit rate.
    }
    // (end inline source)

    // -------------------------------------------------------------
    // Topic: CANFD configuration parameter field accessors
    //
    // OK, now our *class VtlTlmCanFdConfig* will need special accessors to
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
    // OK, here then are the specific accessors for our *class VtlTlmCanFdConfig*,
    // -------------------------------------------------------------

    // (begin inline source)

    // -------------------------------------------------------------
    // Static config 'set' accessors
    void setBaseMsgId( uint16_t baseMsgId ) {
        set_static_config( baseMsgId, 0, 16 ); }
    void setBaseMsgIdAcceptMask( uint16_t baseMsgIdAcceptMask ) {
        set_static_config( baseMsgIdAcceptMask, 16, 16 ); }

    void setExtdMsgId( uint32_t extdMsgId ) {
        set_static_config( extdMsgId, 32, 32 ); }
    void setExtdMsgIdAcceptMask( uint32_t extdMsgIdAcceptMask ) {
        set_static_config( extdMsgIdAcceptMask, 64, 32 ); }

    void setRemoteFrameRespTimer( uint32_t remoteFrameRespTimer ) {
        set_static_config( remoteFrameRespTimer, 96, 32 ); }
    void setBusRecoveryTimer( uint32_t busRecoveryTimer ) {
        set_static_config( busRecoveryTimer, 128, 32 ); }
    void setRetryFrameTimer( uint32_t retryFrameTimer ) {
        set_static_config( retryFrameTimer, 160, 32 ); }

    void setClockOutMode( svBit clockOutMode ) {
        set_static_config( clockOutMode, 192, 1 ); }

    void setRtr( svBit rtr ) {
        set_static_config( rtr, 193, 1 ); }
    void setRtrMask( svBit rtrMask ) {
        set_static_config( rtrMask, 194, 1 ); }

    void setNbtSamplingMod( svBit nbtSamplingMod ) {
        set_static_config( nbtSamplingMod, 195, 1 ); }
    void setDbtSamplingMod( svBit dbtSamplingMod ) {
        set_static_config( dbtSamplingMod, 196, 1 ); }

    void setBundlingEn( svBit bundlingEn ) {
        set_static_config( bundlingEn, 197, 1 ); }

    void setEnableOrMaskImpl( svBit enableOrMaskImpl ) {
        set_static_config( enableOrMaskImpl, 198, 1 ); }

    // Skipping 1 bit for padding

    void setNbtBaudRate( uint8_t nbtBaudRate ) {
        set_static_config( nbtBaudRate, 200, 8 ); }
    void setDbtBaudRate( uint8_t dbtBaudRate ) {
        set_static_config( dbtBaudRate, 208, 8 ); }

    void setNbtJumpWidth( uint8_t nbtJumpWidth ) {
        set_static_config( nbtJumpWidth, 216, 8 ); }
    void setDbtJumpWidth( uint8_t dbtJumpWidth) {
        set_static_config( dbtJumpWidth, 224, 8 ); }

    void setNbtPropPlusPhase1( uint8_t nbtPropPlusPhase1) {
        set_static_config( nbtPropPlusPhase1, 232, 8 ); }
    void setDbtPropPlusPhase1( uint8_t dbtPropPlusPhase1) {
        set_static_config( dbtPropPlusPhase1, 240, 8 ); }

    void setNbtPhase2( uint8_t nbtPhase2 ) {
        set_static_config( nbtPhase2, 248, 8 ); }
    void setDbtPhase2( uint8_t dbtPhase2 ) {
        set_static_config( dbtPhase2, 256, 8 ); }

    void setErrWarnLimitCount( uint8_t errWarnLimitCount ) {
        set_static_config( errWarnLimitCount, 264, 8 ); }
    void setPktRetryCount( uint8_t pktRetryCount ) {
        set_static_config( pktRetryCount, 272, 8 ); }

    // -------------------------------------------------------------
    // Sideband config 'set' accessors
    void setFrameExtdMsgId( uint32_t extdMsgId ) {
        set_sideband_config( extdMsgId, 0, 32 ); }
    void setFrameBaseMsgId( uint16_t baseMsgId ) {
        set_sideband_config( baseMsgId, 32, 16 ); }

    void setFrameType( svBit frameType ) {
        set_sideband_config( frameType, 48, 1 ); }
    void setFrameMsgIdType( svBit frameMsgIdtype ) {
        set_sideband_config( frameMsgIdtype, 49, 1 ); }

    void setFrameEdlType( svBit frameEdltype ) {
        set_sideband_config( frameEdltype, 50, 1 ); }
    void setFrameBrsType( svBit frameBrstype ) {
        set_sideband_config( frameBrstype, 51, 1 ); }
    void setDataLength( uint8_t dataLength ) {
        set_sideband_config( dataLength, 52, 8 ); }

    // -------------------------------------------------------------
    // Configuration queries are always sent back via the return payload of
    // a static configuration update with identical layout.

    // Static config 'get' accessors
    uint16_t getBaseMsgId() const {
        return get_static_config( 0, 16 ); }
    uint16_t getBaseMsgIdAcceptMask() const {
        return get_static_config( 16, 16 ); }

    uint32_t getExtdMsgId() const {
        return get_static_config( 32, 32 ); }
    uint32_t getExtdMsgIdAcceptMask() const {
        return get_static_config( 64, 32 ); }

    uint32_t getRemoteFrameRespTimer() const {
        return get_static_config( 96, 32 ); }
    uint32_t getBusRecoveryTimer() const {
        return get_static_config( 128, 32 ); }
    uint32_t getRetryFrameTimer() const {
        return get_static_config( 160, 32 ); }

    svBit getClockOutMode() const {
        return get_static_config( 192, 1 ); }

    svBit getRtr() const {
        return get_static_config( 193, 1 ); }
    svBit getRtrMask() const {
        return get_static_config( 194, 1 ); }

    svBit getNbtSamplingMod() const {
        return get_static_config( 195, 1 ); }
    svBit getDbtSamplingMod() const {
        return get_static_config( 196, 1 ); }

    svBit getBundlingEn() const {
        return get_static_config( 197, 1 ); }

    svBit getEnableOrMaskImpl() const {
        return get_static_config( 198, 1 ); }

    // Skipping 1 bit for padding

    uint8_t getNbtBaudRate() const {
        return get_static_config( 200, 8 ); }
    uint8_t getDbtBaudRate() const {
        return get_static_config( 208, 8 ); }

    uint8_t getNbtJumpWidth() const {
        return get_static_config( 216, 8 ); }
    uint8_t getDbtJumpWidth() const {
        return get_static_config( 224, 8 ); }

    uint8_t getNbtPropPlusPhase1() const {
        return get_static_config( 232, 8 ); }
    uint8_t getDbtPropPlusPhase1() const {
        return get_static_config( 240, 8 ); }

    uint8_t getNbtPhase2() const {
        return get_static_config( 248, 8 ); }
    uint8_t getDbtPhase2() const {
        return get_static_config( 256, 8 ); }

    uint8_t getErrWarnLimitCount() const {
        return get_static_config( 264, 8 ); }
    uint8_t getPktRetryCount() const {
        return get_static_config( 272, 8 ); }

    // -------------------------------------------------------------
    // Sideband config 'get' accessors
    uint32_t getFrameExtdMsgId() const {
        return get_sideband_config(  0, 32 ); }
    uint16_t getFrameBaseMsgId() const {
        return get_sideband_config(  32, 16 ); }

    svBit getFrameType() const {return get_sideband_config( 48, 1 ); }
    svBit getFrameMsgIdType() const { return get_sideband_config( 49, 1 ); }

    svBit getFrameEdlType() const { return get_sideband_config( 50, 1 ); }
    svBit getFrameBrsType() const { return get_sideband_config( 51, 1 ); }

    uint8_t getDataLength() const { return get_sideband_config( 52, 8 ); }

    // -------------------------------------------------------------
    // Helper functions

    inline void print(
        char* messageBuffer,
        unsigned char* data=nullptr,
        uint8_t dataLength=0 ) {

        uint64_t messageCounter = sprintf(messageBuffer,
            "baseId=%d(0x%x) extId=%d(0x%x) isRemote=%d isExtId=%d "
            "edl=%d brs=%d dlc=%d",
            getFrameBaseMsgId(),
            getFrameBaseMsgId(),
            getFrameExtdMsgId(),
            getFrameExtdMsgId(),
            getFrameType(),
            getFrameMsgIdType(),
            getFrameEdlType(),
            getFrameBrsType(),
            getDataLength() );

        if ( data!=nullptr && dataLength!=0 ) {
            messageCounter += sprintf( messageBuffer + messageCounter,
                " dataLength=%d data=[", dataLength );
            
            for (int i=0; i<dataLength-1; i++)
                messageCounter += sprintf( messageBuffer + messageCounter,
                    "0x%x ", data[i] );
            
            messageCounter += sprintf( messageBuffer + messageCounter, "0x%x]", data[dataLength-1]);
        }
    }

    static void encodeDlc( svBitVecVal& dlc ) {
        if (dlc <= 8);
        else if (dlc <= 12) dlc = 9;
        else if (dlc <= 16) dlc = 10;
        else if (dlc <= 20) dlc = 11;
        else if (dlc <= 24) dlc = 12;
        else if (dlc <= 32) dlc = 13;
        else if (dlc <= 48) dlc = 14;
        else if (dlc <= 64) dlc = 15;
        else {
            printf("CANFD-WARNING: "
                "Failed to encode DLC value [%d], "
                "maximum value is [64]\n", dlc);
        }
    }

    static void decodeDlc( svBitVecVal& dlc ) {
        if (dlc >= 1 && dlc <= 8);
        else {
            switch (dlc) {
                case 9:  dlc = 12; break;
                case 10: dlc = 16; break;
                case 11: dlc = 20; break;
                case 12: dlc = 24; break;
                case 13: dlc = 32; break;
                case 14: dlc = 48; break;
                case 15: dlc = 64; break;
                default:
                    printf("CANFD-WARNING: "
                        "Failed to decode DLC value [%d], "
                        "maximum value is [15]\n", dlc);
            }
        }
    }

    // (end inline source)
};

#endif // _VtlTlmCanFdConfig_h
