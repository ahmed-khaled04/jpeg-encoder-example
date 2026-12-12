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


#ifndef _XlTlmGenericPayloadConfig_h
#define _XlTlmGenericPayloadConfig_h

#include "tlm.h"
#include "uvmc_xl_config.h"
#include <stdlib.h>
#include <vector>


//_________________________________                           ________________
// class XlTlmGenericPayloadConfig \_________________________/ aelashry Oct-25
//----------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Title: class XlTlmGenericPayloadConfig: Generic transactor client API config extension
// ---------------------------------------------------------------------------

// -------------------------------------------------------------
// Topic: Customizing class uvmc_xl_config for Generic configuration
// -------------------------------------------------------------
//
// The ~class XlTlmGenericPayloadConfig~ is a Generic protocol specific _configuration
// extension_ to the TLM generic payload that can be used as an ignorable
// extension to the generic payload transactions used by Generic controller
// transactor model initiators. This class derives from ~class uvmc_xl_config~
// which ultimately derives from ~class tlm_extension~ from the SystemC TLM-2.0
// standard.
//
// This allows for optionally simultaneously updating the configuration when
// using the generic payload for its normal purpose which is to allow the Generic
// controller transactor client to send WRITE or READ transactions along the
// forward path.
//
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
// For ~static config update~ operations the new values of the register fields
// will be propagated from the initiator to the target.
//
// For ~static config query~ operations the current values of the register
// fields on the target side queried (i.e. read) by the initiator.
//
// For example a Generic  transactor IP model's API might allow specification
// of multiple parameters related to the transactions and/or transactor
// register configurations all of which must received over the UVM-Connect'ed
// TLM-2 socket via the TLM GP in any of the 4 modes shown above.
//
// If there is no corresponding pre-defined TLM GP field for a given Generic
// parameter (such as address, command, data, byte enables) then it is passed
// in a special way via TLM GP extensions as either a ~static configuration~
// or a ~sideband configuration~. The next section explains more about this
// in detail.
//
// -------------------------------------------------------------
// Topic: Generic configuration field definitions
// -------------------------------------------------------------
//
// The table shows additional parameters that are passed into the
// Generic transactor's configurations operations, These are all transmitted
// or queried via "sideband configurations".
//
// | ------------------------------------
// | Generic static configuration options (persistent, survives transactions)
// |          NOTE: All of these are part of a "static config (GP ext)"   --+
// |          NOTE: Actual # relevant bits shown next                      |
// |                to data type -----+                                   /
// |                                  |                                  /
// |                                  V                                 L
// |
// | Field            Type        Bits   Description
// | -----------------------------------------------------------------------
// | memoryDepth      uint32_t    [0:31]   specifies number of memory entries
// |                                       in the target memory component
// |
// | memoryWidth      uint8_t     [32:39]  specifies width (in bits) of each
// |                                       memory entry
// |
// | payloadWidth     uint16_t    [40:55]  specifies the payload data width
// |                                       (in bits) used for transactions
// |
// | ------------------------------------
// | Generic sideband configuration options (per-transaction, piggy-backed)
// |          NOTE: All of these are part of a "sideband config (GP ext)" --+
// |          NOTE: Actual # relevant bits shown next                     |
// |                to data type -----+                                  /
// |                                  |                                 /
// |                                  V                                L
// |
// | Field            Type        Bits   Description
// | -----------------------------------------------------------------------
// | srcComponentId   uint32_t    [0:31]   specifies the source component ID
// |                                       of the initiating bus master
// |
// | destComponentId  uint32_t    [32:63]  specifies the destination component
// |                                       ID of the target bus slave
// |
// | memoryOperation  svBit       [64]     specifies the memory access direction:
// |                                       1 = write, 0 = read
// |
// | memoryLearn      svBit       [65]     specifies whether the memory should
// |                                       learn/train (1) or operate normally (0)
//
// -------------------------------------------------------------
// Group: class XlTlmGenericPayloadConfig (SC-side definition)
// -------------------------------------------------------------
//
// Now that we've decided the width of each register field and which
// fields should be included as part of the static configuration vs. the
// sideband configuration, we can define the *class XlTlmGenericPayloadConfig* itself
// as an extension of reusable *class uvmc_xl_config*.
//----------------------------------------------------------------------------

// (begin inline source)

class XlTlmGenericPayloadConfig : public uvmc::uvmc_xl_config {

// (end inline source)

  public:

    // -------------------------------------------------------------
    // Method: ::XlTlmGenericPayloadConfig()
    //
    // And, in the definition of its constructor we can specify the total
    // number of bytes taken up by the static config and that taken up
    // by the sideband config ...

    // (begin inline source)

    XlTlmGenericPayloadConfig()
      : uvmc::uvmc_xl_config(
          ( 32 + 8 + 16 ) / 8,          // staticConfigNumBytes (7 bytes)
                                        //   [0:31]  memoryDepth  (32 bits)
                                        //   [32:39] memoryWidth  (8 bits)
                                        //   [40:55] payloadWidth (16 bits)
          ( 32 + 32 + 1 + 1 + 6 ) / 8 )  // sidebandConfigNumBytes (9 bytes)
                                          //   [0:31]  srcComponentId  (32 bits)
                                          //   [32:63] destComponentId (32 bits)
                                          //   [64]    memoryOperation (1 bit)
                                          //   [65]    memoryLearn     (1 bit)
                                          //   [66:71] padding         (6 bits)
    { }

    ~XlTlmGenericPayloadConfig() {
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

        setMemoryOperation( 1 ); // default to write 
        setMemoryLearn( 0 ); 
    }
    // (end inline source)

    // -------------------------------------------------------------
    // Topic: Generic configuration parameter field accessors
    //
    // OK, now our *class XlTlmGenericPayloadConfig* will need special accessors to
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
    // OK, here then are the specific accessors for our *class XlTlmGenericPayloadConfig*,
    // -------------------------------------------------------------

    // (begin inline source)
        // Static config 'set' accessors
    // Note: memoryDepth, memoryWidth, payloadWidth are persistent static fields;
    void setMemoryDepth( uint32_t memoryDepth ) {
        set_static_config( memoryDepth, 0, 32 );
    }
    void setMemoryWidth( uint8_t memoryWidth ) {
        set_static_config( memoryWidth, 32, 8 );
    }
    void setPayloadWidth( uint16_t payloadWidth ) {
        set_static_config( payloadWidth, 40, 16 );
    }

    // Sideband config 'set' accessors
    void setSrcComponentId(uint32_t srcComponentId) {
        set_sideband_config(srcComponentId, 0, 32); 
    }
    
    void setDestComponentId(uint32_t destComponentId) {
        set_sideband_config(destComponentId, 32, 32); 
    }

    void setMemoryOperation( svBit isWrite ) {
        set_sideband_config( isWrite, 64, 1 );
    }
    void setMemoryLearn( svBit isLearn ) {
        set_sideband_config( isLearn, 65, 1 );
    }


    // Configuration queries are always sent back via the return payload of
    // a static configuration update with identical layout.
    
    // Static config 'get' accessors
    uint32_t getMemoryDepth() const {
        return get_static_config( 0, 32 ); }
    uint8_t getMemoryWidth() const {
        return (uint8_t)get_static_config( 32, 8 ); }
    uint16_t getPayloadWidth() const {
        return (uint16_t)get_static_config( 40, 16 ); }

    // Sideband config 'get' accessors
    uint32_t getSrcComponentId() const {
        return get_sideband_config(  0, 32 ); }
    uint32_t getDestComponentId() const {
        return get_sideband_config(  32, 32 ); }


    svBit getMemoryOperation() const {
        return (svBit)get_sideband_config( 64, 1 ); }
    svBit getMemoryLearn() const {
        return (svBit)get_sideband_config( 65, 1 ); }

        
    

    // -------------------------------------------------------------
    // Helper functions
    void printSideband( char* messageBuffer )
    {
        sprintf( messageBuffer,
            "srcComponentId=%d(0x%x), destComponentId=%d(0x%x)",
            getSrcComponentId(), getSrcComponentId(),
            getDestComponentId(), getDestComponentId());
    }

    void printMemoryParameters( char* messageBuffer )
    {
        sprintf( messageBuffer,
            "memoryDepth=%u(0x%x), memoryWidth=%u(0x%x)",
            getMemoryDepth(), getMemoryDepth(),
            getMemoryWidth(), getMemoryWidth());
    }

    static inline void print(char* messageBuffer, uint8_t * dataPtr, unsigned frameLength)
    {
        uint64_t messageCounter = 0;
        messageCounter += sprintf(messageBuffer,
                                " dataLength=%u",
                                frameLength);
        if(dataPtr != nullptr && frameLength != 0) 
        {
            messageCounter += sprintf(messageBuffer + messageCounter, " data=[");
            for (unsigned i = 0; i < frameLength - 1; i++)
                messageCounter += sprintf(messageBuffer + messageCounter, "0x%x ",  dataPtr[i]);
            messageCounter += sprintf(messageBuffer + messageCounter, "0x%x]", dataPtr[frameLength - 1]);
        }
    }

    // (end inline source)
};

#endif // _XlTlmGenericPayloadConfig_h
