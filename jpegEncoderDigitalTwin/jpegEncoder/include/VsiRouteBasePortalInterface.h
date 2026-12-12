//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiRouteBasePortalInterface_h
#define _VsiRouteBasePortalInterface_h

#include <sstream>
#include <vector>
#include <deque>
#include <map>
#include <bits/stdc++.h>

#include "unistd.h"

#include "systemc.h"
#include "svdpi.h"
#include "tlm.h"

#include "IvnNode.h"
#include "VsiRoutePortalDefs.h"

#include "VsiTimeSync.h"

#include "VsiPthreadEvent.h"
#include "VsiRouteDefs.h"
#include "VsiRouteGpioConfig.h"
#include "XlPwmConfig.h"
#include "VsiTlmCommon.h"

#ifndef __MINGW32__
#include "VsiRouteAxiMapper.h"
#endif

#include "async_event.h"

using std::string;
using namespace tlm;

//_________________________________                           ________________
// class VsiRouteBasePortalInterface \_________________________/ markma 3-16-21
//----------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Title: class VsiRouteBasePortalInterface: Base portal interface to VSI Route
// ---------------------------------------------------------------------------
//
// The ~class VsiRouteBasePortalInterface~ is the common class that's inherited
// by all VSI portal interfaces and is responsible for the direct communication
// with the VSI Route using the VsiRoute system bus node library.
// This class has a POSIX thread that receives any packet from the VSI Route
// and distributes it to the correct VSI portal to be processed to the VSI
// backplane.
// It also manages the time synchronization with the VSI Route.
//----------------------------------------------------------------------------

template <typename vsiRouteDataType>
struct RecvStruct{
    std::queue<vsiRouteDataType> packets;
    async_event event;
};

// The X_Protocol currently represents the AXI packets and doesn't support
// any other protocol.
typedef RecvStruct<struct IvnNodeXProtocol*>  RecvXProtocolStruct;
typedef RecvStruct<struct IvnNodeCan*>        RecvCanStruct;
typedef RecvStruct<struct IvnNodeEthernet*>   RecvEthStruct;
typedef RecvStruct<struct IvnNodeLin*>        RecvLinStruct;

class VsiRouteBasePortalInterface: public sc_module {

    SC_HAS_PROCESS(VsiRouteBasePortalInterface);

  public:
    VsiTimeSync* vsiTimeSync;

    // VsiPthreadEvent that notifies the POSIX thread to start
    static VsiPthreadEvent dStartRecvPthreadEvent;

    // This map is for storing each port ID, in case of AXI, GPIO, PWM and SPI,
    // and channel number in CAN and ETH, as the key of the map, each with its
    // corresponding event that would be notified when a packet is received.
    static std::map <int, RecvXProtocolStruct*> spiRecvMap;
    static std::map <int, RecvXProtocolStruct*> pwmRecvMap;
    static std::map <int, RecvXProtocolStruct*> gpioRecvMap;
    static std::map <int, RecvXProtocolStruct*> axiRecvMap;
    static std::map <int, RecvCanStruct*> canRecvMap;
    static std::map <int, RecvCanStruct*> canFdRecvMap;
    static std::map <int, RecvEthStruct*> ethRecvMap;
    static std::map <int, RecvLinStruct*> linRecvMap;

    static sc_event dStartVsiRoutePortalInterface;
    static sc_event dRtosInterrupt;

    static bool isExit;

  protected:
    static bool isConnectionInitialized;

  private:
    static bool isBasePortalCalled;

    static VSI_ROUTE_SYNC_MODE dSyncMode;
    static bool dVsiRouteInterfaceEnabled;
    static std::string dPlatformName;
    static struct IvnNodeConfiguration dBusConfig;

    static std::vector <VSI_ROUTE_PORTAL_PROTOCOL> dProtocol;
    
    // XProtocol channel assignments (dynamically configurable)
    static std::map<VSI_ROUTE_PORTAL_PROTOCOL, unsigned char> dXProtocolChannels;
    
    void startVsiTimeSyncThread();
    void startPeriodicDataExchangeThread();
    void dBusConfigInit();

  public:
    //-------------------------------------------
    // Constructors/Destructors

    VsiRouteBasePortalInterface( sc_module_name name );
    virtual ~VsiRouteBasePortalInterface();

    // -------------------------------------------------------------
    // ::initVsiRouteConnection()
    //
    // These functions TODO
    //---------------------------------------------------------

    static void addVsiRoutePortalProtocol(VSI_ROUTE_PORTAL_PROTOCOL protocol);
    static bool initVsiRouteConnection(
        unsigned char verbosityLevel,
        const char* vsiRouteServerIp,
        const unsigned long vsiRouteDataExchangePort = DEFAULT_VSI_ROUTE_DATA_EXCHANGE_PORT,
        const unsigned long vsiRouteQuantSyncPort = DEFAULT_VSI_ROUTE_QUANT_SYNC_PORT);

    static void rtosInterrupt();

    // Used to set the platformName parameter to be passed to the config while
    // instantiating the connection with the VSI Route. 
    static void setPlatformName( std::string platformName );

    // Called from the FabricServer to inform the VsiTimeSync terminate
    // callback function to stop simulation when termination packet is received
    // from the VSI-Route.
    // If not called, then nothing will happen when the termination packet is
    // received from the VSI-Route, and the FabricServer would be responsible
    // for stopping the simulation.
    static void triggerVsiDisconnectFlag() {
        VsiTimeSync::isVsiDisconnect = true;
    }

    // Setters for data exchange rate and time sync period.
    static void setDataExchangeRate( const unsigned long vsiRouteDataExchangeRateNs );
    static void setSyncPeriod( const unsigned long vsiRouteSyncPeriodNs );
    static void enablePeriodicDataExchange( bool flag );

    // Setters and getters for sync mode between VSI-FabricServer and VSI-Route.
    static void setSyncMode( VSI_ROUTE_SYNC_MODE syncMode );
    static VSI_ROUTE_SYNC_MODE getSyncMode();

    // Setters and getters for vsiRoute interface mode
    static void enableVsiRouteInterface(bool vsiRouteInterfaceEnabled);
    static bool isVsiRouteInterfaceEnabled();
    static bool isConnectionClosed();

    // XProtocol channel configuration methods
    static void setXProtocolChannel(VSI_ROUTE_PORTAL_PROTOCOL protocol, unsigned char channelNumber);
    static unsigned char getXProtocolChannel(VSI_ROUTE_PORTAL_PROTOCOL protocol);
    static void clearXProtocolChannels();

  public:
    // -------------------------------------------------------------
    // ::sendRequestToVsiRoute()
    //
    // These functions send and receive AXI VsiRoute packets to the VsiRoute bus
    // by calling VsiRoute node library methods.
    //---------------------------------------------------------

    bool sendRequestToVsiRoute( IvnNodeXProtocol *XProtocolMsg );
    bool sendRequestToVsiRoute( IvnNodeCan *CANMsg );
    bool sendRequestToVsiRoute( IvnNodeEthernet *ETHMsg );
    bool sendRequestToVsiRoute( IvnNodeLin *LINMsg );

    // -------------------------------------------------------------
    // ::recvVsiRouteThread()
    // ::recvVsiRouteThreadWrapper()
    //
    // POSIX thread function and its wrapper, used in receiving AXI
    // packets from the VsiRoute bus blockingly.
    //---------------------------------------------------------

    void recvVsiRouteThread();
    static void *recvVsiRouteThreadWrapper( void *context );

  protected:
    //---------------------------------------------------------
    // Error handlers                         -- markma 3-16-21
    //---------------------------------------------------------

    void warnVsiRouteNodeNotInitialized(
        const char *functionName ) const
    {
        char messageBuffer[1024];
        sprintf( messageBuffer,
            "%s: @%lldns VsiRoute node connection not initialized.\n",
            functionName, convert.timeInNs() );
        VSI_WARN( MSG_VSI_PORTAL, messageBuffer );
    }

    void errorSendingPacketToVsiRoute(
        const char *functionName,
        const char *protocolName,
        int line, const char *file ) const
    {
        char messageBuffer[1024];
        sprintf( messageBuffer,
            "%s: @%lldns Error on sending '%s' packet to VSI-Route "
            "[line #%d of '%s'].\n",
            functionName, convert.timeInNs(), protocolName, line, file );
        VSI_ERROR( MSG_VSI_PORTAL, messageBuffer );
        isExit=true;
    }

    static void genericFatalMessage(
        const char *functionName,
        const char *message,
        int line=0, const char *file=NULL)
    {
        char messageBuffer[1024];
        VsiCommon::genericMessage(
            messageBuffer, functionName, message, line, file );
        VSI_SC_FATAL( MSG_VSI_PORTAL, messageBuffer );
    }

    void errorOnTransportSyncStatus(
        const char *functionName,
        const char *socketName,
        tlm::tlm_sync_enum expectedSyncStatus,
        tlm::tlm_sync_enum actualSyncStatus,
        int line, const char *file) const
    {
        char messageBuffer[1024];
        VsiTlmCommon::errorOnTransportSyncStatus(
            messageBuffer, functionName, socketName,
            expectedSyncStatus, actualSyncStatus, line, file );
        VSI_SC_FATAL( MSG_VSI_PORTAL, messageBuffer );
    }

    void errorOnTransportStatus(
        const char *functionName,
        const char *socketName,
        tlm::tlm_response_status expectedStatus,
        tlm::tlm_response_status actualStatus,
        int line, const char *file) const
    {
        char messageBuffer[1024];
        VsiTlmCommon::errorOnTransportStatus(
            messageBuffer, functionName, socketName,
            expectedStatus, actualStatus, line, file );
        VSI_SC_FATAL( MSG_VSI_PORTAL, messageBuffer );
    }

    void errorOnTransportPhase(
        const char *functionName,
        const char *socketName,
        tlm::tlm_phase expectedPhase,
        tlm::tlm_phase actualPhase,
        int line, const char *file ) const
    {
        char messageBuffer[1024];
        VsiTlmCommon::errorOnTransportPhase(
            messageBuffer, functionName, socketName,
            expectedPhase, actualPhase, line, file );
        VSI_SC_FATAL( MSG_VSI_PORTAL, messageBuffer );
    }

};

#endif // _VsiRouteBasePortalInterface_h
