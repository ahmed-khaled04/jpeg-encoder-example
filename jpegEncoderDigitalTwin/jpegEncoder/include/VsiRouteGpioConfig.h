
//---------------------------------------------------------------------------//
// Unpublished work. Copyright 2024 Siemens                                  //
//                                                                           //
// This material contains trade secrets or otherwise confidential            //
// information owned by Siemens Industry Software Inc. or its affiliates     //
// (collectively, "SISW"), or its licensors. Access to and use of this       //
// information is strictly limited as set forth in the Customer's applicable //
// agreements with SISW.                                                     //
//---------------------------------------------------------------------------//

#ifndef _VsiRouteGpioConfig_h
#define _VsiRouteGpioConfig_h

#include <stdio.h>
#include <cstdint>
#include <cstring>

enum gpioMode {
    GPIO_PHYSICAL = 0,
    GPIO_VIRTUAL = 1
};

//__________________________                                   _______________
// class VsiRouteGpioConfig \_________________________________/ markma Aug-24
//----------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Title: class VsiRouteGpioConfig: Header mapper for GPIO protocol
// ---------------------------------------------------------------------------
//
// This class is responsible for setting up the AXI header with the correct
// values to be sent over X_Protocol in the Address field.
//
// The GPIO packet content is divided as follows:
// - 8 bits  - RTL DtComp (Digital Twin Component)
//               Represents the RTL DUT instance ID and is set in the VP side.
// - 8 bits  - RTL Port ID:
//               Represents the RTL port number of the DUT and is set in the
//               VP side.
// - 32 bits - state:
//               Holds the protocol type (i.e. AXI = 0, Interrupt = 1, AHB = 2)
// - 32 bits - value:
//               Holds the protocol type (i.e. AXI = 0, Interrupt = 1, AHB = 2)
// - 8 bits  - portIdSrc:
//               Sender is Master/Slave (i.e. Slave = 0, Master = 1)
// - 8 bits  - portIdDest:
//               Read or Write. (i.e. Write = 0, Read = 1)
// - 8 bits  - mode:
//               Extra bits that we don't currently use but could be usefull
//               in the future.
//----------------------------------------------------------------------------

class VsiRouteGpioConfig
{
  public:
    uint8_t compIdSrc;  //ecuSrc
    uint8_t compIdDest; //ecuDest
    uint32_t state;
    uint32_t value;     //data
    uint8_t portIdSrc;  //portSrc
    uint8_t portIdDest; //portDest
    uint8_t mode;

  public:
    //-------------------------------------------
    // Constructors/Destructors

    VsiRouteGpioConfig();
    ~VsiRouteGpioConfig();

    //-------------------------------------------
    // ::setDefaults()
    //
    // Sets the default values of the GPIO packet.
    void setDefaults();

    //-------------------------------------------
    // ::getGpioSrcId()
    // ::getGpioDestId()
    //
    // Returns the source and destination ID of GPIO packet which consists of
    // the component ID in the 8 MSBs and the port ID in the 8 LSBs.
    uint16_t getGpioSrcId();
    uint16_t getGpioDestId();

    //-------------------------------------------
    // ::print()
    //
    // Fills the empty buffer passed as argument with a message string
    // that contains GPIO packet content.
    void print( char* messageBuffer );

} __attribute__((packed));

#endif // _VsiRouteGpioConfig_h
