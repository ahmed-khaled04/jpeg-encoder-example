//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiRouteBaseNode_h
#define _VsiRouteBaseNode_h

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sstream>
#include <iostream>

#include "IvnNode.h"

#include "VsiCommon.h"

class VsiRouteBaseNode
{
  private:
    static struct IvnNodeConfiguration dConfig;

  public:
    VsiRouteBaseNode();  

    static bool vsiRouteInit( const char* vsiRouteServerIp, unsigned long vsiRouteServerPort, unsigned long vsiRouteServerSyncPort=0 );
    bool vsiRouteRecv() {
        VSI_WARN(MSG_VSI_NODE, "VsiRouteBaseNode::vsiRouteRecv() not implemented\n");
        return false;
    }
    bool vsiRouteSend() {
        VSI_WARN(MSG_VSI_NODE, "VsiRouteBaseNode::vsiRouteSend() not implemented\n");
        return false;
    }

    void printData( unsigned numBytes, unsigned char *data );

    static void enableCan();
    static void enableCanFd();
    static void enableEth();
    static void enableAxi();
    static void enableGpio();
    static void enablePwm();
    static void enableSpi();

    static void enableVerbose();
    static void setNonBlocking();

    static void callbackSyncFromVsiRoute( Sync_pkt_buffer vsiRouteTime );
    static void callbackTerminateFromVsiRoute( Sync_pkt_buffer vsiRouteTime );

};

#endif // _VsiRouteBaseNode_h
