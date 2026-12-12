//--------------------------------------------------------------------------//
// Siemens EDA                                                              //
// Unpublished work. (C) Copyright 2025 Siemens                             //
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

#ifndef _VtlTlmLinSlaveConfig_h
#define _VtlTlmLinSlaveConfig_h

#define INTERBYTE_SPACES_SIZE 8

#include "tlm.h"
#include <stdlib.h>
#include <vector>
#include "uvmc_xl_config.h"


//____________________________                                ________________
// class VtlTlmLinSLaveConfig \______________________________/ ziaeha3f Mar-25
//----------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Title: class VtlTlmLinSlaveConfig:
//                           LIN Slave transactor client API config extension
// ---------------------------------------------------------------------------

// -------------------------------------------------------------
// Topic: Customizing class uvmc_xl_config for LIN Slave configuration
// -------------------------------------------------------------

// The ~class VtlTlmLinSlaveConfig~ is a LIN protocol specific _configuration
// extension_ to the TLM generic payload that can be used as an ignorable
// extension to the generic payload transactions used by LIN slave
// transactor model initiators. This class derives from ~class uvmc_xl_config~
// which ultimately derives from ~class tlm_extension~ from the SystemC TLM-2.0
// standard.
//
// Specifically it can be used to specify VTL LIN slave transactor
// configurations and to allow ~config query~ and ~config update~ operations
// on those configurations.
//
// For more extensive documentation on the VTL LIN slave transactor on which
// this ~class VtlTlmLinSlaveConfig~ and associated
// ~class VtlTlmLinSlaveBridge~ are based, please see the user guide at
// ~$VELOCE_XACTOR_HOME/can/docs/veloce_tl_lin_user.pdf~.
//
// This extension is ignorable as per the definition of _ignorable extensions_
// in the TLM-2.0 LRM. If not specified, configurations are not updated
// in the transactor - just the bus transaction is sent.
//
// So, it is possible to send a transaction to the target conduit in
// 2 modes:
//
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
// For example a LIN slave transactor IP model's API might allow specification
// of multiple parameters related to the transactions and/or transactor
// register configurations all of which must received over the UVM-Connect'ed
// TLM-2 socket via the TLM GP in any of the 2 modes shown above.
//
// If there is no corresponding pre-defined TLM GP field for a given LIN
// parameter (such as address, command, data, byte enables) then it is passed
// in a special way via TLM GP extensions as either a ~static configuration~
// or a ~sideband configuration~. The next section explains more about this
// in detail.
//
// -------------------------------------------------------------
// Topic: LIN SLave configuration field definitions
// -------------------------------------------------------------
//
// The table shows the parameters that are passed into the LIN Slave
// transactor's configurations operations, These are all transmitted
// or queried via "static configurations".
//
// |
// | ------------------------------------
// | LIN Slave static configuration options
// |          NOTE: All of these are part of a "static config (GP ext)" --+
// |          NOTE: Actual # relevant bits shown next                     |
// |                to data type -----+                                  /
// |                                  |                                 /
// |                                  V                                L
// |
// | node_id          uint8_t  [8]    the address of the slave node being
// |                                  addressed in a Diagnostic Request as
// |                                  an 8 bit number.
// |
// | supplier_id      uint16_t [16]   Supplier ID is assigned to each LIN
// |                                  consortium member as a 16 bit number.
// |
// | function_id      uint16_t [16]   Function ID is assigned to the product
// |                                  by the supplier to make it unique.
// |
// | variant_id       uint8_t  [8]    Variant ID is an 8 bit value specifying
// |                                  the variant.
// |
// | serial_number    uint32_t [32]   Serial number is used to identify
// |                                  a specific instance of a slave node as
// |                                  a 32 bit number.
// |    
// | interbyteSpaces  uint32_t [8*32] Specifies the interbyte space between
// |                                  data bytes.
// |
// -------------------------------------------------------------

// -------------------------------------------------------------
// Group: class VtlTlmLinSlaveConfig (SC-side definition)
// -------------------------------------------------------------
//
// Now that we've decided the width of each register field and which
// fields should be included as part of the static configuration vs. the
// sideband configuration, we can define the *class VtlTlmLinSlaveConfig* itself
// as an extension of reusable *class uvmc_xl_config*.
//----------------------------------------------------------------------------

// (begin inline source)

class VtlTlmLinSlaveConfig : public uvmc::uvmc_xl_config {

// (end inline source)

  public:
    // -------------------------------------------------------------
    // Method: ::VtlTlmLinSlaveConfig()
    //
    // And, in the definition of its constructor we can specify the total
    // number of bytes taken up by the static config and that taken up
    // by the sideband config ...

    // (begin inline source)

    VtlTlmLinSlaveConfig()
        : uvmc::uvmc_xl_config(
            ( 8 + 16*2 + 8 + 32 + 32*8 ) / 8, // staticConfigNumBytes
            ( 8*1 ) / 8  ) // sidebandConfigNumBytes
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
        //setSlaveFilters(filters);
        std::vector <unsigned int>interbyteSpaces = {30, 0, 20, 10, 30, 0, 20, 10};
        setInterByteSpace( interbyteSpaces );
    }
        // (end inline source)

    // -------------------------------------------------------------
    // Topic: LIN Slave configuration parameter field accessors
    //
    // OK, now our *class VtlTlmLinSlaveConfig* will need special accessors to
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
    // OK, here then are the specific accessors for our *class VtlTlmLinSlaveConfig*,
    // -------------------------------------------------------------

    // (begin inline source)

    // -------------------------------------------------------------
    // Static config 'set' accessors

    void setNodeId( uint8_t nodeId ) {
        set_static_config( nodeId, 0, 8 );
    }
    void setSupplierId( uint16_t supplierId ) {
        set_static_config( supplierId, 8, 16 );
    }
    void setFunctionId( uint16_t functionId ) {
        set_static_config( functionId, 24, 16 );
    }
    void setVariantId( uint8_t variantId ) {
        set_static_config( variantId, 40, 8 );
    }
    void setSerialNumber( uint32_t serialNumber ) {
        set_static_config( serialNumber, 48, 32 );
    }

    void setInterByteSpace( const std::vector <unsigned int>interbyteSpaces ) {
        uint8_t i;
        for( i=0; i < interbyteSpaces.size(); i++ ) {
            uint32_t currentOffset = 80 + (i * 32); 
            set_static_config( interbyteSpaces[i], currentOffset, 32 );
        }
    }


    void setFrameDirection( svBit isRTL ) {
        set_sideband_config( isRTL, 0, 1 );
    }

    // -------------------------------------------------------------
    // Configuration queries are always sent back via the return payload of
    // a static configuration update with identical layout.

    uint8_t getNodeId() {
        return get_static_config( 0, 8 );
    }
    uint16_t getSupplierId( ) {
        return get_static_config( 8, 16 );
    }
    uint16_t getFunctionId() {
        return get_static_config( 24, 16 );
    }
    uint8_t getVariantId() {
        return get_static_config( 40, 8 );
    }
    uint32_t getSerialNumber() {
        return get_static_config( 48, 32 );
    }

    void getInterByteSpaces( std::vector<unsigned int> &interbyteSpaces ) const {
        uint8_t i;
        for( i=0; i < INTERBYTE_SPACES_SIZE; i++ ) {
            uint32_t currentOffset = 80 + (i * 32); 
            interbyteSpaces.push_back( get_static_config( currentOffset, 32 ) );
        }
    }

    svBit getFrameDirection () {
        return get_sideband_config( 0, 1 );
    }


    void print( char* messageBuffer ) {
        int counter = 0;
        counter += sprintf( messageBuffer + counter,
            "nodeId=%x, supplierId=%d, functionId=%d, variantId=%d, "
            "serialNumber=%d, ", getNodeId(), getSupplierId(), getFunctionId(),
            getVariantId(), getSerialNumber() );

        std::vector<unsigned int> interbyteSpaces;
        getInterByteSpaces( interbyteSpaces );

        counter += sprintf( messageBuffer + counter, "interbyteSpaces=[ ");
        int i;
        for( i=0; i < INTERBYTE_SPACES_SIZE; i++ ) {
            counter += sprintf( messageBuffer + counter,
                "%02d ", interbyteSpaces[i] );
        }
        counter += sprintf( messageBuffer + counter, "]\n");
    }
};

#endif // _VtlTlmLinSlaveConfig_h
