//--------------------------------------------------------------------------//
// Siemens EDA                                                              //
// Unpublished work. (C) Copyright 2024 Siemens                             //
//                                                                          //
// This material contains trade secrets or otherwise confidential           //
// information owned by Siemens Industry Software Inc. or its affiliates    //
// (collectively, "SISW"), or its licensors. Access to and use of this      //
// information is strictly limited as set forth in the Customer's           //
// applicable agreements with SISW.                                         //
//                                                                          //
// This material (reprints of pages, PDFs, complete code examples) may not  //
// be copied, distributed, or otherwise disclosed outside of the Customers //
// facilities without the express written permission of SISW, and may not   //
// be used in any way not expressly authorized by SISW.                     //
//--------------------------------------------------------------------------//


#ifndef _XlTlmGpioConfig_h
#define _XlTlmGpioConfig_h

#include "tlm.h"
#include "uvmc_xl_config.h"


// (begin inline source)

class XlTlmGpioConfig : public uvmc::uvmc_xl_config {

// (end inline source)

  public:

    // -------------------------------------------------------------
    // Method: ::XlTlmGpioConfig()
    //
    //

    // (begin inline source)

    XlTlmGpioConfig()
      : uvmc::uvmc_xl_config(
          0,                 // staticConfigNumBytes
          ( 32*2 ) / 8 )     // sidebandConfigNumBytes
    { }
    // (end inline source)

    void setDefaults() {
        memset( get_raw_sideband_config(), 0, get_sideband_config_num_bytes() );

        // Set up default values in this transactor's sideband configuration.
        setState( 0 );         // Default to data frame vs. remote frame
        setValue( 0 );    // Default to Base ID only vs. Extd ID
    }

    // Sideband config 'set' accessors
    void setState( uint32_t state ) {
        set_sideband_config( state, 0, 32 ); }

    void setValue( uint32_t value ) {
        set_sideband_config( value, 32, 32 ); }

    // Configuration queries are always sent back via the return payload of
    // a static configuration update with identical layout.

    // Sideband config 'get' accessors
    uint32_t getState() const {
        return get_sideband_config( 0, 32 ); }

    uint32_t getValue() const {
        return get_sideband_config(  32, 32 ); }

    // Helper functions
    void print( char* messageBuffer ) {

        sprintf( messageBuffer,
            "value=0x%08X, state=0x%08X\n", getValue(), getState());
    } 

    // (end inline source)

};

#endif // _XlTlmGpioConfig_h

