
//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiRouteGpioNode_h
#define _VsiRouteGpioNode_h

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sstream>
#include <iostream>

#include "IvnNode.h"

#include "VsiCommon.h"
#include "VsiRouteBaseNode.h"
#include "VsiRouteGpioConfig.h"

#define DEFAULT_GPIO_CHANNEL   5

class VsiRouteGpioNode : public VsiRouteBaseNode
{
  private:
    struct IvnNodeXProtocol GPIORecMsg;
    struct IvnNodeXProtocol GPIOSendMsg;

    unsigned char dChannelNumber;

    uint8_t dCompIdSrc;
    uint8_t dPortIdSrc;

    uint8_t dCompIdDest;
    uint8_t dPortIdDest;


  public:

    VsiRouteGpioNode(unsigned int channel=DEFAULT_GPIO_CHANNEL);

    void setSrcId( uint32_t id );
    void setDestId( uint32_t id );

    bool vsiRouteRecv( uint32_t &value, uint32_t &state );
    bool vsiRouteSend( uint32_t value,  uint32_t state );
    void print( VsiRouteGpioConfig *gpioConfig );

};

#endif // _VsiRouteGpioNode_h
