
//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiRouteCanNode_h
#define _VsiRouteCanNode_h

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sstream>
#include <iostream>

#include "IvnNode.h"

#include "VsiCommon.h"
#include "VsiRouteBaseNode.h"

#define DEFAULT_CAN_CHANNEL   0

class VsiRouteCanNode : public VsiRouteBaseNode
{
  private:
    struct IvnNodeCan CANRecvMsg;
    struct IvnNodeCan CANSendMsg;

    unsigned char dChannelNumber;

  public:

    VsiRouteCanNode(unsigned int channel=DEFAULT_CAN_CHANNEL);  

    bool vsiRouteRecv(uint64_t &id, uint8_t* data, uint16_t &dataLength, uint64_t &timeStamp);
    bool vsiRouteRecv(uint64_t &id, uint8_t* data, uint16_t &dataLength);
    bool vsiRouteSend(uint64_t &id, uint8_t* data, uint16_t &dataLength);

};

#endif // _VsiRouteCanNode_h
