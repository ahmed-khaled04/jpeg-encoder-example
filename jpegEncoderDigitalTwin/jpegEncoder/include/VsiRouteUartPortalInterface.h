//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2025 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiRouteUartPortalInterface_h
#define _VsiRouteUartPortalInterface_h

#include <sstream>

#include "VsiRouteBasePortalInterface.h"



//_____________________________                               _______________
// class VsiRouteUartPortalInterface \_____________________________/ hamfat8y 11-11-25
//----------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Title: class VsiRouteUartPortalInterface: UART portal interface to VsiRoute automotive bus
// ---------------------------------------------------------------------------
//
// The class vsiRouteUartPortalInterface is dummy portal interface that will be used mainly
// for setting up the XProtocol channel for UART communication with the VsiRoute automotive bus.
//
// -------------------------------------------------------------
// Topic: VsiRouteUartPortalInterface TLM-2.0 UART TLM bus interface sockets
// -------------------------------------------------------------
//
//----------------------------------------------------------------------------

class VsiRouteUartPortalInterface : public VsiRouteBasePortalInterface {

  private:

    // Represents the channel number on which the UART packets would be sent
    // or received on through the VSI-Route.
    // For UART, it's set with a dynamic value via constructor parameter.
    uint8_t dXProtocolCh;


    // (end inline source)

  public:
    //-------------------------------------------
    // Constructors/Destructors

    VsiRouteUartPortalInterface(
        sc_module_name name,
        uint8_t XProtocolCh );

};

#endif // _VsiRouteUartPortalInterface_h