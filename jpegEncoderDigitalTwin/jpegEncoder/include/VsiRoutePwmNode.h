
//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiRoutePwmNode_h
#define _VsiRoutePwmNode_h

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sstream>
#include <iostream>

#include "IvnNode.h"

#include "VsiCommon.h"
#include "VsiRouteBaseNode.h"
#include "XlPwmConfig.h"

#define DEFAULT_PWM_CHANNEL   4

class VsiRoutePwmNode : public VsiRouteBaseNode
{
  private:
    struct IvnNodeXProtocol PWMRecMsg;
    struct IvnNodeXProtocol PWMSendMsg;

    unsigned char dChannelNumber;

    uint8_t dConnectionId;

  public:

    VsiRoutePwmNode(
        unsigned int connectionId,
        unsigned int channel=DEFAULT_PWM_CHANNEL );

    bool vsiRouteRecv( uint64_t &period, uint8_t &dutyCycle );
    bool vsiRouteSend( uint64_t period,  uint8_t dutyCycle );
    void print( XlPwmConfig *pwmData );
};

#endif // _VsiRoutePwmNode_h
