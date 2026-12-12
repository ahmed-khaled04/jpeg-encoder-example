//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VelSysConnectTimeSync_h
#define _VelSysConnectTimeSync_h

#include <sstream>
#include "unistd.h"

#include "systemc.h"
#include "svdpi.h"
#include "tlm.h"

#include "ConvertVpiSimTime.h"

#include "IvnNode.h"
#include "VsiRoutePortalDefs.h"

#include "XlSyscTimeAdvancer.h"
#include "XlSyscTlmTimeServer.h"

#include "VsiCommon.h"

enum VSI_ROUTE_SYNC_MODE
{
  VSI_ROUTE_NO_SYNC = 0,
  VSI_ROUTE_EVENT_SYNC = 1,
  VSI_ROUTE_QUANT_SYNC = 2,
};

using std::string;

//___________________                                         ________________
// class VsiTimeSync \_______________________________________/ markma 3-16-21
//----------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Title: class VsiTimeSync: VSI time synchronization
// ---------------------------------------------------------------------------
//
// The ~class VsiTimeSync~ is for handling the time synchronization between
// VSI-Route and VSI-FabricServer in case Quant-Sync mode is enabled, keeping
// all VSI components completely in sync at any point during simulation.
//----------------------------------------------------------------------------

class VsiTimeSync : public sc_module {

  SC_HAS_PROCESS( VsiTimeSync );

  private:
    static uint64_t vsiRouteSyncPeriodNs; 
    static uint64_t vsiRouteDataExchangeRateNs;

    static bool isPeriodicDataExchangeEnabledFlag;
    static sc_event vsiRoutePeriodicDataExchangeEvent;

    static bool vsiRouteSyncFinished;
    static bool vsiRouteSyncTriggered;

    static bool isRecvTerminationPacket;

  public:
    static bool isVsiDisconnect;
    static bool isConnectionTerminated;

  private:
    static inline void waitFlag( bool &flag );
    static inline void notifyFlag( bool &flag );

  public:
    VsiTimeSync( sc_module_name name );
    ~VsiTimeSync();

    // SystemC thread spawned by VsiVsiRouteBasePortalInterface if Quant-Sync mode
    // is enabled, and is responsible for advancing SystemC time when VSI-Route
    // calls the sync callback function.
    void syncThread();

    // SystemC thread spawned by VsiVsiRouteBasePortalInterface, and is responsible
    // for notifying rtosInterrupt event used inside the VsiVsiRoutePortals to put
    // packets received from VSI-Route on the FabricServer backplane
    // at specific time.
    void internalRtosTimerThread( sc_event* rtosInterruptEvent );

    // Setters and getters for sync period.
    static void setVsiRouteSyncPeriodNs( uint64_t syncPeriod );
    static uint64_t getVsiRouteSyncPeriodNs();

    // Setters and getters for data exchange rate.
    static void setVsiRouteDataExchangeRateNs( uint64_t dataExchangeRate );
    static uint64_t getVsiRouteDataExchangeRateNs();

    // Setters and getter for periodic data exchange status.
    static void enableVsiRouteDataExchangeAtRtosInterrupt( bool flag );
    static bool isPeriodicDataExchangeEnabled();

    // Callback function called by VSI-Route after termination packet is sent
    // for handling simulation exit.
    static void callbackTerminateFromVsiRoute( Sync_pkt_buffer vsiRouteTime );

    // Callback function called by VSI-Route after every sync period elapses.
    static void callbackSyncFromVsiRoute( Sync_pkt_buffer vsiRouteTime );
    static void callbackSyncFromVsiRouteEnabled( Sync_pkt_buffer vsiRouteTime );
};

#endif // _VelSysConnectTimeSync_h
