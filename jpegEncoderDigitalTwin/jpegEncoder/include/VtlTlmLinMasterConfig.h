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

#ifndef _VtlTlmLinMasterConfig_h
#define _VtlTlmLinMasterConfig_h

#define INTERBYTE_SPACES_SIZE 8

#include "tlm.h"
#include <stdlib.h>
#include <vector>
#include "uvmc_xl_config.h"


//_____________________________                               ________________
// class VtlTlmLinMasterConfig \_____________________________/ ziaeha3f Mar-25
//----------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Title: class VtlTlmLinMasterConfig:
//                         LIN Master transactor client API config extension
// ---------------------------------------------------------------------------

// -------------------------------------------------------------
// Topic: Customizing class uvmc_xl_config for LIN Master configuration
// -------------------------------------------------------------

// The ~class VtlTlmLinMasterConfig~ is a LIN protocol specific _configuration
// extension_ to the TLM generic payload that can be used as an ignorable
// extension to the generic payload transactions used by LIN Master
// transactor model initiators. This class derives from ~class uvmc_xl_config~
// which ultimately derives from ~class tlm_extension~ from the SystemC TLM-2.0
// standard.
//
// Specifically it can be used to specify VTL LIN Master transactor
// configurations and to allow ~config query~ and ~config update~ operations
// on those configurations.
//
// This allows for optionally simultaneously updating the configuration when
// using the generic payload for its normal purpose which is to allow the LIN
// Master transactor client to send WRITE or READ transactions along the
// forward path.
//
// For more extensive documentation on the VTL LIN Master transactor on which
// this ~class VtlTlmLinMasterConfig~ and associated
// ~class VtlTlmLinMasterBridge~ are based, please see the user guide at
// ~$VELOCE_XACTOR_HOME/can/docs/veloce_tl_lin_user.pdf~.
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
// For example a LIN Master transactor IP model's API might allow specification
// of multiple parameters related to the transactions and/or transactor
// register configurations all of which must received over the UVM-Connect'ed
// TLM-2 socket via the TLM GP in any of the 4 modes shown above.
//
// If there is no corresponding pre-defined TLM GP field for a given LIN
// parameter (such as address, command, data, byte enables) then it is passed
// in a special way via TLM GP extensions as either a ~static configuration~
// or a ~sideband configuration~. The next section explains more about this
// in detail.
//
// -------------------------------------------------------------
// Topic: LIN Master configuration field definitions
// -------------------------------------------------------------
//
// The table shows additional parameters that are passed into the
// LIN Master transactor's configurations operations, These are all transmitted
// or queried via "static configurations".
//
// | ------------------------------------
// | LIN Master static configuration options
// |          NOTE: All of these are part of a "static config (GP ext)" --+
// |          NOTE: Actual # relevant bits shown next                     |
// |                to data type -----+                                  /
// |                                  |                                 /
// |                                  V                                L
// |    
// | interbyteSpaces     uint32_t [8*32] Specifies the interbyte space between
// |                                     data bytes.
// |
// | no_of_clk_per_bit   uint8_t  [6]    Clocks per bit.
// |
// | time_base           uint16_t [11]   Time Base of the cluster.
// |
// | sys_clk_freq        uint16_t [11]   System Clock Frequency in KHz.
// |


// | ------------------------------------
// | LIN Master sideband config options
// |    NOTE: Actual # relevant bits shown next
// |          to data type ---+
// |                          |
// |                          V
// |
// | frame_jitter        uint8_t  [4]  Refers to the deviation in the timing of
// |                                   frame transmission from its ideal timing
// |
// | type_of_frame       uint8_t  [2]  Type of frame if UCF, ETF and SF.
// |
// | frame time          uint8_t  [8]  frame time in time base.

// -------------------------------------------------------------
// Group: class VtlTlmLinMasterConfig (SC-side definition)
// -------------------------------------------------------------
//
// Now that we've decided the width of each register field and which
// fields should be included as part of the static configuration vs. the
// sideband configuration, we can define the *class VtlTlmLinSlaveConfig* itself
// as an extension of reusable *class uvmc_xl_config*.
//----------------------------------------------------------------------------

// (begin inline source)

class VtlTlmLinMasterConfig : public uvmc::uvmc_xl_config {

  public:

    // -------------------------------------------------------------
    // Method: ::VtlTlmLinSlaveConfig()
    //
    // And, in the definition of its constructor we can specify the total
    // number of bytes taken up by the static config and that taken up
    // by the sideband config ...

    // (begin inline source)

    VtlTlmLinMasterConfig()
        : uvmc::uvmc_xl_config(
            ( 8 + 16*2 + 32*8 ) / 8, // staticConfigNumBytes
            ( 8*3 ) / 8 )  // sidebandConfigNumBytes
    {
        setDefaults();
    }

    ~VtlTlmLinMasterConfig() {
        //delete slaveConfig;
    }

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
        std::vector <unsigned int> interbyteSpaces = {30, 0, 20, 10, 30, 0, 20, 10};
        setInterByteSpace( interbyteSpaces );
    }

    // (end inline source)

    // -------------------------------------------------------------
    // Topic: LIN Slave configuration parameter field accessors
    //
    // OK, now our *class VtlTlmLinMasterConfig* will need special accessors to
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
    // OK, here then are the specific accessors for our *class VtlTlmLinMasterConfig*,
    // -------------------------------------------------------------

    // (begin inline source)

    // -------------------------------------------------------------
    
    // lin_master_node_timing_param_s
    void setNumOfClkPerBit( uint8_t numOfClkPerBit ) {
        set_static_config( numOfClkPerBit, 0, 8 );
    }
    void setTimeBase( uint16_t timeBase ) {
        set_static_config( timeBase, 8, 16 );
    }
    void setSysClkFreq( uint16_t sysClkFreq ) {
        set_static_config( sysClkFreq, 24, 16 );
    }
    void setInterByteSpace( const std::vector <unsigned int>interbyteSpaces ) {
        uint8_t i;
        for( i=0; i < interbyteSpaces.size(); i++ ) {
            uint32_t currentOffset = 40 + (i * 32); 
            set_static_config( interbyteSpaces[i], currentOffset, 32 );
        }
    }

    // lin_frame_s
    void setFrameJitter( uint8_t frameJitter ) {
        set_sideband_config( frameJitter, 0, 8 );
    }
    void setTypeOfFrame( uint8_t typeOfFrame ) {
        set_sideband_config( typeOfFrame, 8, 8 );
    }
    void setFrameTime( uint8_t frameTime ) {
        set_sideband_config( frameTime, 16, 8 );
    }

    // Configuration queries are always sent back via the return payload of
    // a static configuration update with identical layout.

    // lin_master_node_timing_param_s
    uint8_t getNumOfClkPerBit() {
        return get_static_config( 0, 8 );
    }
    uint16_t getTimeBase() {
        return get_static_config( 8, 16 );
    }
    uint16_t getSysClkFreq() {
        return get_static_config( 24, 16 );
    }
    void getInterByteSpaces( std::vector<unsigned int> &interbyteSpaces ) const {
        uint8_t i;
        for( i=0; i < INTERBYTE_SPACES_SIZE; i++ ) {
            uint32_t currentOffset = 40 + (i * 32); 
            interbyteSpaces.push_back( get_static_config( currentOffset, 32 ) );
        }
    }
    // lin_frame_s
    uint8_t getFrameJitter() {
        return get_sideband_config( 0, 8 );
    }
    uint8_t getTypeOfFrame() {
        return get_sideband_config( 8, 8 );
    }
    uint8_t getFrameTime() {
        return get_sideband_config( 16, 8 );
    }

    void printStatic( char* messageBuffer ) {
        int counter = 0;
        counter += sprintf( messageBuffer + counter,
            "numOfClkPerBit=%d, timeBase=%d, sysClkFreq=%d, ",
            getNumOfClkPerBit(), getTimeBase(), getSysClkFreq() );

        std::vector<unsigned int> interbyteSpaces;
        getInterByteSpaces( interbyteSpaces );

        counter += sprintf( messageBuffer + counter, "interbyteSpaces=[ ");
        int i;
        for( i=0; i < INTERBYTE_SPACES_SIZE; i++ ) {
            counter += sprintf( messageBuffer + counter, "%02d ", interbyteSpaces[i] );
        }
        counter += sprintf( messageBuffer + counter, "]\n");
    }

    void printSideband( char* messageBuffer ){
        int counter = 0;
        
        counter += sprintf( messageBuffer + counter,
            "frameJitter=%d, frameTime=%d, typeOfFrame=",
            getFrameJitter(), getFrameTime());
        switch( getTypeOfFrame() ) {
            case 0:
                counter += sprintf( messageBuffer + counter, "UCF" );
                break;
            case 1:
                counter += sprintf( messageBuffer + counter, "ETF" );
                break;
            case 2:
                counter += sprintf( messageBuffer + counter, "SF" );
                break;
            default:
                counter += sprintf( messageBuffer + counter, "ERR[%d]",
                    getTypeOfFrame() );
                break;
        }
    }
};

#endif // _VtlTlmLinMasterConfig_h
