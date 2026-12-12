
//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiRouteAxiNode_h
#define _VsiRouteAxiNode_h

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sstream>
#include <iostream>

#include "IvnNode.h"

#include "VsiCommon.h"
#include "VsiRouteBaseNode.h"
#include "VsiRouteAxiMapper.h"

#define DEFAULT_AXI_CHANNEL   7

class VsiRouteAxiNode : public VsiRouteBaseNode
{
  private:
    struct IvnNodeXProtocol AXIRecMsg;
    struct IvnNodeXProtocol AXISendMsg;

    unsigned char dChannelNumber;
    bool dEnableStrobes;

  public:

    VsiRouteAxiNode(unsigned int channel=DEFAULT_AXI_CHANNEL);

    bool vsiRouteRecv( VsiRouteAxiMapper &axiHeader, uint64_t &address, uint8_t* data, uint32_t &dataLength );
    bool vsiRouteSend( VsiRouteAxiMapper &axiHeader, uint64_t address, uint8_t* data, uint32_t dataLength );

    void enableStrobes( bool enable ) { dEnableStrobes = enable; }

};

#endif // _VsiRouteAxiNode_h
