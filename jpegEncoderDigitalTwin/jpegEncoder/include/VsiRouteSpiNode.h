
//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2025 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiRouteSpiNode_h
#define _VsiRouteSpiNode_h

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sstream>
#include <iostream>

#include "IvnNode.h"

#include "VsiCommon.h"
#include "VsiRouteBaseNode.h"

#define DEFAULT_SPI_CHANNEL   3

struct VsiSpiAddrStruct {
    uint8_t connectionId;
    uint8_t slaveSelect;
} __attribute__((packed));

union VsiSpiAddr {
    VsiSpiAddrStruct addressStruct;
    uint16_t address;
} __attribute__((packed));

class VsiRouteSpiNode : public VsiRouteBaseNode
{
  private:
    struct IvnNodeXProtocol SPIRecMsg;
    struct IvnNodeXProtocol SPISendMsg;

    unsigned char dChannelNumber;

    uint8_t dConnectionId;

  public:

    VsiRouteSpiNode(
        unsigned int connectionId,
        unsigned int channel=DEFAULT_SPI_CHANNEL );

    bool vsiRouteRecv( uint8_t* data, uint32_t &dataLength, uint8_t &slaveSelect );
    bool vsiRouteSend( uint8_t* data, uint32_t dataLength, uint8_t slaveSelect );
    void print( IvnNodeXProtocol *spiPacket );
};

#endif // _VsiRouteSpiNode_h
