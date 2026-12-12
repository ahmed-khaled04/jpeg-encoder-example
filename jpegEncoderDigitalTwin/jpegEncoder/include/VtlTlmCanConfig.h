//============================================================================
// @(#) $Id: VtlTlmCanConfig.h 1972 2021-05-20 10:17:03Z markma $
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


#ifndef _VtlTlmCanConfig_h
#define _VtlTlmCanConfig_h

#include "tlm.h"
#include "uvmc_xl_config.h"


//_______________________                                     ________________
// class VtlTlmCanConfig \___________________________________/ johnS 1-24-2018
//----------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Title: class VtlTlmCanConfig: CAN transactor client API config extension
// ---------------------------------------------------------------------------

// -------------------------------------------------------------
// Topic: Customizing class uvmc_xl_config for CAN configuration
// -------------------------------------------------------------
//
// The ~class VtlTlmCanConfig~ is a CAN protocol specific _configuration
// extension_ to the TLM generic payload that can be used as an ignorable
// extension to the generic payload transactions used by CAN controller
// transactor model initiators. This class derives from ~class uvmc_xl_config~
// which ultimately derives from ~class tlm_extension~ from the SystemC TLM-2.0
// standard.
//
// Specifically it can be used to specify VTL CAN transactor configurations
// and to allow ~config query~ and ~config update~ operations on those
// configurations.
//
// This allows for optionally simultaneously updating the configuration when
// using the generic payload for its normal purpose which is to allow the CAN
// controller transactor client to send WRITE or READ transactions along the
// forward path.
//
// For more extensive documentation on the VTL CAN transactor on which this
// ~class VtlTlmCanConfig~ and associated ~class VtlTlmCanDriver~ are based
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
// - Send a transaction + *sideband confuration* update, by specifying
//   a config extension piggy-backed on a non-empty mainstream TLM GP
// - *Update* the ~static configuration only~, by specifying extension and
//   indicating *numBytes=0, is_write()* in TLM GP (all other fields of the
//   TLM GP are unused in this mode)
// - *Query* the ~static configuration only~, by specifying extension and
//   indicating *numBytes=0, is_read()* in the TLM GP (all other fields of the
//   TLM GP are unused in this mode)
//
// For ~static config upate~ operations the new values of the register fields
// will be propgated from the initiator to the target.
//
// For ~static config query~ operations the current values of the register
// fields on the target side queried (i.e. read) by the initiator.
//
// For example a CAN  transactor IP model's API might allow specification
// of multiple parameters related to the transactions and/or transactor
// register configurations all of which must received over the UVM-Connect'ed
// TLM-2 socket via the TLM GP in any of the 4 modes shown above.
//
// If there is no corresponding pre-defined TLM GP field for a given CAN
// parameter (such as address, command, data, byte enables) then it is passed
// in a special way via TLM GP extensions as either a ~static configuration~
// or a ~sideband configuration~. The next section explains more about this
// in detail.
//
// -------------------------------------------------------------
// Topic: CAN configuration field definitions
// -------------------------------------------------------------
//
// The following tables show our CAN target IP's API parameters and how
// they map directly to TLM GP fields or indirectly to config extension
// fields. See the VTL ~CANSys.hxx~ header file fo more details about
// these parameters.
//
// The first table shows "workhorse" transaction parameters that are
// sent/received with each VTL CAN _put data frame_ and _get data frame_
// operation,
//
// | ------------------------------------
// | CAN sideband config options (calls to put/get_data_frame())
// |    NOTE: Actual # relevant bits shown next
// |          to data type ---+
// |                          |
// |                          V
// |
// | frame params   Data type     What it is        TLM GP parameter
// | ---------      ---------     ----------        ----------------
// |
// | data_payload   uint64_t [64] payload           sideband config (GP payload)
// |
// | frame_extd_
// |   message_id   uint32_t [18] 18 bit extd id    sideband config (GP payload)
// |
// | frame_base_    uint16_t [11] 11 bit base id    sideband config (GP payload)
// |   message id
// |
// | data_length    uint8_t  [4]  data length       sideband config (GP payload)
// |
// | frame_type     svBit    [1]  remote vs data    sideband config (GP paylaod)
// |
// | frame_msg_
// |   id_type      svBit    [1]  extd vs base-only sideband config (GP payload)
// |
// | (padding)               [6]  padding of sideband config to byte alignment
//
// In particular the put/get data frame arguments above, while contained
// in a sideband configuration object, are actually transmitted and received
// wholly via the TLM GP data payload argument. For this, special usage,
// we can flexibly set the sideband configuration data array to point directly
// to the TLM GP data payload pointer to pick off the fields that are to be
// ~set~ or ~get~ as needed.
//
// The second table shows additional parameters that are passed into the
// CAN transactor's _update configuration_ operation and some of the other
// config options such as overload frame count, error injection config,
// debug mode, and querying of error counters. These are all transmitted
// or queried via "static configurations".
//
// | ------------------------------------
// | CAN static configuration options (calls to update_configuration())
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
// | sampling_mod           svBit    [1]   sampling mode
// |
// | bundling_en            svBit    [1]   enabling/disable frame bundling
// |
// | enble_OR_mask_impl     svBit    [1]   mask operation select
// |
// | (padding)                       [2]   padding to byte alignment
// |
// | baud_rate_prescaler    uint8_t  [6]   baud rate prescaler quantum
// |
// | jump_width             uint8_t  [2]   max quanta to extend/shorten bit time
// |
// | prop_segment_plus_     uint8_t  [4]   max quanta to extend/shorten bit time
// |   phase1_buff          uint8_t  [3]   prop+phase1 time segment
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
// Group: class VtlTlmCanConfig (SC-side definition)
// -------------------------------------------------------------
//
// Now that we've decided the width of each register field and which
// fields should be included as part of the static configuration vs. the
// sideband configuration, we can define the *class VtlTlmCanConfig* itself
// as an extension of reusable *class uvmc_xl_config*.
//----------------------------------------------------------------------------

// (begin inline source)

class VtlTlmCanConfig : public uvmc::uvmc_xl_config {

// (end inline source)

  public:

    // -------------------------------------------------------------
    // Method: ::VtlTlmCanConfig()
    //
    // And, in the definition of its constructor we can specify the total
    // number of bytes taken up by the static config and that taken up
    // by the sideband config ...

    // (begin inline source)

    VtlTlmCanConfig()
      : uvmc::uvmc_xl_config(
          ( 16*2 + 32*5 + 8*1 + 8*6) / 8,           // staticConfigNumBytes
          ( 64*1 + 32*1 + 16*1 + 8*1 + 8*1 ) / 8 )  // sidebandConfigNumBytes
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

        setBaudRate(0);
        setJumpWidth(0);
        setPropPlusPhase1(5);
        setPhase2(2);
        setSamplingMod(0);

        setErrWarnLimitCount(0);
        setPktRetryCount(3);
        setRemoteFrameRespTimer(0);
        setBusRecoveryTimer(0);
        setRetryFrameTimer(0);

        // Set up default values in this transactor's sideband configuration.
        setFrameType( 0 );         // Default to data frame vs. remote frame
        setFrameMsgIdType( 0 );    // Default to Base ID only vs. Extd ID
    }
    // (end inline source)

    // -------------------------------------------------------------
    // Topic: CAN configuration parameter field accessors
    //
    // OK, now our *class VtlTlmCanConfig* will need special accessors to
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
    // OK, here then are the specific accessors for our *class VtlTlmCanConfig*,
    // -------------------------------------------------------------

    // (begin inline source)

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

    void setSamplingMod( svBit samplingMod ) {
        set_static_config( samplingMod, 195, 1 ); }

    void setBundlingEn( svBit bundlingEn ) {
        set_static_config( bundlingEn, 196, 1 ); }

    void setEnableOrMaskImpl( svBit enableOrMaskImpl ) {
        set_static_config( enableOrMaskImpl, 197, 1 ); }

    // Skipping 2 bits for padding

    void setBaudRate( uint8_t baudRate ) {
        set_static_config( baudRate, 200, 8 ); }

    void setJumpWidth( uint8_t jumpWidth ) {
        set_static_config( jumpWidth, 208, 8 ); }

    void setPropPlusPhase1( uint8_t propPlusPhase1) {
        set_static_config( propPlusPhase1, 216, 8 ); }

    void setPhase2( uint8_t phase2 ) {
        set_static_config( phase2, 224, 8 ); }

    void setErrWarnLimitCount( uint8_t errWarnLimitCount ) {
        set_static_config( errWarnLimitCount, 232, 8 ); }
    void setPktRetryCount( uint8_t pktRetryCount ) {
        set_static_config( pktRetryCount, 240, 8 ); }

    // Sideband config 'set' accessors
    void setDataPayload( uint64_t dataPayload ) {
        set_sideband_config( dataPayload, 0, 32 );
        set_sideband_config( dataPayload>>32, 32, 32 ); }

    void setFrameExtdMsgId( uint32_t extdMsgId ) {
        set_sideband_config( extdMsgId, 64, 32 ); }
    void setFrameBaseMsgId( uint16_t baseMsgId ) {
        set_sideband_config( baseMsgId, 96, 16 ); }

    void setDataLength( uint8_t dataLength ) {
        set_sideband_config( dataLength, 112, 8 ); }

    void setFrameType( svBit frameType ) {
        set_sideband_config( frameType, 120, 1 ); }
    void setFrameMsgIdType( svBit frameMsgIdtype ) {
        set_sideband_config( frameMsgIdtype, 121, 1 ); }

    // Configuration queries are always sent back via the return payload of
    // a static configuration update with identical layout.

    // Static config 'get' accessors
    uint16_t getBaseMsgId() const { return get_static_config(  0, 16 ); }
    uint16_t getBaseMsgIdAcceptMask() const {
        return get_static_config( 16, 16 ); }

    uint32_t getExtdMsgId() const { return get_static_config(  32, 32 ); }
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

    svBit getSamplingMod() const {
        return get_static_config( 195, 1 ); }

    svBit getBundlingEn() { return get_static_config( 196, 1 ); }

    svBit getEnableOrMaskImpl() const {
        return get_static_config( 197, 1 ); }

    // Skipping 2 bit for padding

    uint8_t getBaudRate() const {
        return get_static_config( 200, 8 ); }

    uint8_t getJumpWidth() const {
        return get_static_config( 208, 8 ); }

    uint8_t getPropPlusPhase1() const {
        return get_static_config( 216, 8 ); }

    uint8_t getPhase2() const {
        return get_static_config( 224, 8 ); }

    uint8_t getErrWarnLimitCount() const {
        return get_static_config( 232, 8 ); }
    uint8_t getPktRetryCount() const {
        return get_static_config( 240, 8 ); }

    // Sideband config 'get' accessors
    uint64_t getDataPayload() {
        uint64_t ret = get_sideband_config( 32, 32 );
        ret <<= 32; ret |= get_sideband_config( 0, 32 );
        return ret;
    }

    uint32_t getFrameExtdMsgId() const {
        return get_sideband_config(  64, 32 ); }
    uint16_t getFrameBaseMsgId() const {
        return get_sideband_config(  96, 16 ); }

    uint8_t getDataLength() const { return get_sideband_config(  112, 8 ); }

    svBit getFrameType() const { return get_sideband_config( 120, 1 ); }
    svBit getFrameMsgIdType() const { return get_sideband_config( 121, 1 ); }

    // -------------------------------------------------------------
    // Helper functions

    inline void print(char* messageBuffer, bool byteRepresent=false) 
    {
        uint64_t messageCounter = sprintf(messageBuffer,
                "baseId=%d(0x%x) extId=%d(0x%x) isRemote=%d isExtId=%d",
                getFrameBaseMsgId(),
                getFrameBaseMsgId(),
                getFrameExtdMsgId(),
                getFrameExtdMsgId(),
                getFrameType(),
                getFrameMsgIdType());

        uint8_t dataLength = getDataLength();
        uint64_t data      = getDataPayload();

        if (byteRepresent && dataLength != 0) 
        {
            unsigned char* dataPtr = reinterpret_cast<unsigned char*>(&data);
            messageCounter += sprintf(messageBuffer + messageCounter, " dataLength=%d data=[", dataLength);
            
            for (int i = 0; i < dataLength - 1; i++)
                messageCounter += sprintf(messageBuffer + messageCounter, "0x%x ", dataPtr[i]);
            
            messageCounter += sprintf(messageBuffer + messageCounter, "0x%x]", dataPtr[dataLength-1]);
        }
        else if(dataLength != 0)
        {
            messageCounter += sprintf(messageBuffer + messageCounter, " dataLength=%d data=0x%016llx", dataLength, (unsigned long long)data);
        }
    }
    // (end inline source)
};

#endif // _VtlTlmCanConfig_h
