//============================================================================
// @(#) $Id: XlRemoteTlmConduitPkg.h 2013 2022-05-08 06:17:20Z jstickle $
//============================================================================

//--------------------------------------------------------------------------//
// Siemens EDA                                                              //
// Unpublished work. (C) Copyright 2021 Siemens                             //
//                                                                          //
// This material contains trade secrets or otherwise confidential           //
// information owned by Siemens Industry Software Inc. or its affiliates    //
// (collectively, "SISW"), or its licensors. Access to and use of this      //
// information is strictly limited as set forth in the Customer's           //
// applicable agreements with SISW.                                         //
//                                                                          //
// This material (reprints of pages, PDFs, complete code examples) may not  //
// be copied, distributed, or otherwise disclosed outside of the Customer’s //
// facilities without the express written permission of SISW, and may not   //
// be used in any way not expressly authorized by SISW.                     //
//--------------------------------------------------------------------------//

#ifndef _XlRemoteTlmConduitPkg_h
#define _XlRemoteTlmConduitPkg_h

#include <stdio.h>

#ifdef XL_TLM_REMOTE_SYSC_CLIENT
#include "systemc.h"
#endif

#include "XlTlmConduitBasePkg.h"

namespace XlTlm {

//__________________________                                  ________________
// class XlRemoteTlmConduit \________________________________/ johnS 8-13-2012
//----------------------------------------------------------------------------

//----------------------------------------------------------------------------
// Title: TLM fabric connection and configuration API
//----------------------------------------------------------------------------

class XL_TLM_MS_DECLSPEC XlRemoteTlmConduit : public XlTlmConduitBase {

  protected:

    tlm::tlm_generic_payload *dBTransportTrans;

#ifdef XL_TLM_REMOTE_SYSC23_CLIENT
    sc_event dIsBTransportComplete;
    //sc_mutex dBTransportLock;
    sc_event dBTransportLock;
#endif

  public:
    //---------------------------------------------------------
    // Constructors/Destructors
    //---------------------------------------------------------

    XlRemoteTlmConduit( ConduitKind remoteSideKind );
    ~XlRemoteTlmConduit();

    //---------------------------------------------------------
    // Accessors
    //---------------------------------------------------------

    int isRemoteSideATarget() const {
        return conduitKind() == CONDUIT_IS_A_TARGET; }

    static bool imAServer(); // Indicates I'm a fabric server.
    static bool imAClient(); // Indicates I'm a remote fabric client.

    //---------------------------------------------------------
    // ::yield()
    // ::bTransportCallbackSendResponse()
    // ::checkForBTransportInProgress();
    ///
    // This methods are for internal use only and are not part of
    // the public singleton XlRemoteTlmConduit API.
    //---------------------------------------------------------
    static void yieldToServer();
    void yield();
    void bTransportCallbackSendResponse( tlm::tlm_generic_payload *trans );
    void checkForBTransportInProgress( tlm::tlm_generic_payload &trans );

    //------------------------------------------------------------------------
    // Topic: Server connection calls
    //
    // - ::connectToClient()
    // - ::listenForAllClients()
    // - ::disconnectFromClient()
    //
    // These are all static functions.
    //
    // The function ::connectToClient() pre-establishes which clients this
    // server will accept connections from.
    // 
    // NOTE: There are two overloaded variations. The first is often used for
    // single client applications where the domain and port are pre-established
    // as either the default [AF_UNIX, 50101], or values set separately via the
    // setDomain() and setPortNum() accessors. The second is more typically
    // used with multi-client applications and let's you pass domain and
    // portNum explicitly into each call to to add a new client. This way each
    // pre-registered client can be given a different port number.
    //
    // The function ::listen() blocks until all required clients connect before
    // allowing the simulation to proceed. This syncs all clients
    // with time=0 of the simulation.
    //
    // Note: Additional clients can connect later on "on-the-fly"
    // but they will have missed the opportunity for any time 0
    // or reset synchronization.
    //---------------------------------------------------------

    // (begin inline source)
    static void connectToClient( const char *clientId );
    static void connectToClient(
        const char *clientId, unsigned domain, unsigned portNum );
    static void listenForAllClients();
    static void disconnectFromClient( const char *clientId );
#ifdef SUPPORT_FAULT_TOLERANT_FABRIC
    // These functions are used to support fault tolerant fabric operation. 
    // They are used to support a client that has been disconnected from 
    // the server and is attempting to reconnect.
    static void reconnectClient( const char *clientId );
    static void openReconnectSocket( const char *clientId );
    static bool isReconnectPending( unsigned clientIndex );
    static void acceptAndFinalizeReconnect( const char *clientId );
    static bool wasDisconnected( unsigned clientIndex );
#endif // SUPPORT_FAULT_TOLERANT_FABRIC
    // (end inline source)

    //---------------------------------------------------------
    // Function: ::createAlias()
    //
    // Create alias for peer ID. Often used to create simple ID names
    // for HDL-side paths.
    //---------------------------------------------------------

    // (begin inline source)
    static void createAlias( const char *aliasName, const char *actualName );
    // (end inline source)

    //---------------------------------------------------------
    // Function: ::createQuantumKeeper()
    //
    // This function, used on server side only, creates a required quantum
    // keeper for use by SystemC 2.3 clients that use a more sophisticated
    // time sync algorithm that supports timed SystemC 2.3 clients.
    //---------------------------------------------------------

    // (begin inline source)
    static void createQuantumKeeper( const char *pathToQuantumKeeper );
    // (end inline source)

    //---------------------------------------------------------
    // Topic: Client connection calls
    // 
    // - ::connectToServer()
    // - ::disconnectFromServer()
    // - ::connect()
    // - ::scStart()
    //
    // These are all static functions.
    //
    // The function ::connectToServer() pre-establishes the remote connection
    // between this client and the TLM fabric server. It returns a handle
    // denoting that server for subsequent ::connect() calls for each
    // individual TLM-2.0 socket.
    //
    // The call, ::connect() Connects this instance of an XlRemoteTlmConduit
    // to a remote endpoint, i.e.,
    // - this initiator to remote target,
    // - this target to remote initiator,
    // - this analysis port to remote subscribers,
    // - this subscriber to remote analysis port.
    //
    // Any call to ::connect() will fail if a connection to a
    // server has not hitherto been established via exactly
    // 1 call to ::connectToServer.
    //
    // The call ::scStart() is used in place of conventional sc_start() to
    // launch the main client simulation service loop for SystemC 2.3 clients
    // only. It provides an enhanced algorithm for coordinating client-side
    // SystemC simulator advance with the server-side advance.
    //---------------------------------------------------------

    // (begin inline source)
    static void connectToServer( const char *clientId, const char *serverUrl );
    static void disconnectFromServer( bool isKeepServerAlive=false );
    virtual void connect( const char *conduitId );
    static void scStart();
    // (end inline source)

    //---------------------------------------------------------
    // Topic: Batch scripting replay() function.
    // 
    // ::replay()
    //---------------------------------------------------------

    // (begin inline source)
    static void replay( const char *binFileName );
    // (end inline source)

    //---------------------------------------------------------
    // Topic: Quantum sync control
    // 
    // - ::setQuantumSyncIntervalNs()
    // - ::setQuantumSyncRatio()
    // - ::setFreezeWarpMode()
    //
    // | QuantumSyncInterval    QuantumSyncRatio
    // | (default=0)            (default=1)
    // | -------------------    ----------------
    // |  0                      1             UNTIMED_SC_MODE (default)
    // |  0                      0             EVENT_SYNC_MODE
    // | -1                     >0             HIFI_TIMED_MODE
    // | >0                     >0             QUANT_SYNC_MODE
    // | >0                      0             FREE_RUN_ASYNC_MODE (*)
    // |  X                      X             FREEZE_WARP_MODE (special)
    //
    // The revised SystemC kernel execution algorithm supports
    // 5 different modes (quant sync adaptive mode not yet supported):
    //   - "untimed sysc" mode (requires untimed SysC client) (UNTIMED_SC_MODE)
    //   - "performance event-sync'ed" mode (EVENT_SYNC_MODE)
    //   - "hi-fidelity time-sync'ed" mode (HIFI_TIMED_MODE)
    //   - "loosely quantum sync'ed" mode (QUANT_SYNC_MODE)
    //   - "free-running async" mode (FREE_RUN_ASYNC_MODE) (* not supported !)
    //   - "freeze warp" mode (FREEZE_WARP_MODE)
    //
    // Return values: previous value of setting
    //---------------------------------------------------------

    // (begin inline source)
    static int setQuantumSyncIntervalNs( int intervalNs );
    static int setQuantumSyncRatio( int ratio );
    static void setFreezeWarpMode( int enable );
    // (end inline source)

    //---------------------------------------------------------
    // Topic: EVENT_SYNC_MODE synchronization control API
    // 
    // This section describes the EVENT_SYNC_MODE synchronization mode of the
    // TLM fabric.
    //
    // This is a special mode that gets similar performance to UNTIMED_SC_MODE
    // yet also supports timed remote SystemC clients which UNTIMED_SC_MODE
    // does not. The catch is that some special API calls must be made by the
    // application code to utilize this mode whereas with all the other
    // supported sync modes (UNTIMED_SC_MODE, HIFI_TIMED_MODE, QUANT_SYNC_MODE)
    // no special API calls are needed. So essentially a tradeoff between
    // performance and ease-of-use for timed SystemC TLM fabric clients.
    //
    // So, to handle the more special case where proper yielding to the
    // ~FabricServer~ for handling of TLM target socket callbacks in the
    // ~RemoteClient~ and waiting for special event conditions from the
    // server-side that are signaled via those callbacks, the following API
    // function can be utilized,
    //
    // - ::eventYield()
    //
    // Explicitly using this function is a slightly more advanced use model but
    // still one that is quite feasible and fairly straightforward to use.
    //
    // This call provides an ~event yield~ mechanism to allow multiple SystemC
    // threads (i.e. SC_THREAD's) to have concurrent overlapping time consuming
    // transactions into the TLM fabric.
    //
    // This API can only be used in EVENT_SYNC_MODE and allows even timed
    // remote SystemC clients to do synchronizations with the server-side only
    // at times of exchanges of relevant events. And thus the knowledge of when
    // yields can take place must be controlled explicitly by the client
    // application, in contrast to the other sync modes (~UNTIMED~,
    // ~HIFI_TIMED~, ~QUANT_SYNC~ modes) in which synchronization is done
    // implicitly by the infrastructure.
    //
    // In a situation where there is only one main thread, this degenerates
    // down to a simple application where there is no need for arbitration
    // among different SC_THREADs.
    //
    // The interesting case is where there are one or more SC_THREADs in play
    // that need support for overlapping interactions with the TLM fabric
    // server-side (such as overlapping ::b_transport() ops initiated from the
    // client or overlapping threads that are waiting for notifications from
    // initiators on the server-side.
    //
    // In this case the EVENT_SYNC_MODE API can be used to allow multiple
    // concurrent transactional operations among the main thread and worker
    // SC_THREADs.
    //
    // These operations fall into 2 categories,
    //
    // - Initiation of transactions to the TLM fabric (i.e. ~TLM initiators~)
    // - Receiving of transactions from the TLM fabric via callbacks (i.e. ~TLM
    //   targets~)
    //
    // The yield operation allows SC_THREAD's to declare, ~"I've done all I
    // need for now, I'll yield until a certain condition signaled from the
    // server-side becomes true".~
    //
    // A typical seqeuence of operations for a given thread is,
    //
    // |   Initiate one or more WRITE or READ transactions;
    // |
    // |   while( NOT condition I'm waiting for )
    // |     Perform yield operation;
    //
    // Here's an example of a thread that wants to wait for a CAN protocol RX
    // frame to arrive from the ~FabricServer~,
    //
    // | // For remote frame requests, if in EVENT_SYNC_MODE, yield for expected
    // | // RX frame response from remote TLM fabric server CAN slave model.
    // |
    // | if( XlRemoteTlmConduit::isEventSyncMode() ){
    // |     // Block on event condition from server-side
    // |     while( !dHasRxCanFrameArrived )
    // |         XlRemoteTlmConduit::eventYield();
    // |     dHasRxCanFrameArrived = false;
    // | }
    // | ...
    // | // Continue operations that do no yielding to FabricServer but may
    // | // block SC_THREAD on other local blocking conditions.
    //
    // In this case *dHasRxCanFrameArrived* is the event yield condition that
    // gets set inside an *::nb_transport_fw()* callback initiated from the
    // server-side on one of this ~RemoteClient~'s TLM-2.0 target sockets.
    //
    // Note that if an application is simply initiating a blocking function
    // such as a ::b_transport() or a time advancer ::advanceNs() call, there
    // is no need for the ::eventYield() call above. That is already built
    // into any TLM fabric blocking function calls that go across to the
    // FabricServer. For example,
    //
    // |   tx->b_transport( dTxTrans, delay );
    //
    // or, in the case of a time advance,
    //
    // |   XlTlmTimeAdvancer::advanceNs( RTOS_TIMEOUT_IN_NS );
    //
    // Here are the API declarations which are public static methods in
    // *class XlRemoteTlmConduit*,
    //---------------------------------------------------------

    // (begin inline source)
    static void eventYield();
    // (end inline source)

    //---------------------------------------------------------
    // Topic: ASYNC_NOTIFY synchronization control API
    //
    // This section describes the ASYNC_NOTIFY asynchronous notification
    // feature of the TLM fabric. This feature is, at present, only supported
    // for RawcTlm clients of the TLM fabric. Please see
    // $UVMC_HOME/src/connect/rawc_tlm/RawcTlmApiThreaded.h for more details.

    // (begin inline source)
    static void asyncNotify();
    static void inhibitServerYield();
    // (end inline source)

    //---------------------------------------------------------
    // ::bTransport()                           johnS 10-1-2012
    // ::nbTransportFw()
    // ::nbTransportBw()
    //
    // Remote <-> Fabric calls
    //---------------------------------------------------------

    virtual void bTransport(
        tlm::tlm_generic_payload &trans /*, unsigned long long *delay = NULL*/ );

    virtual tlm::tlm_sync_enum nbTransportFw(
        tlm::tlm_generic_payload &trans, tlm::tlm_phase &phase,
        /*unsigned long long *delay = NULL,*/
        bool isPipelined = false );

    virtual tlm::tlm_sync_enum nbTransportBw(
        tlm::tlm_generic_payload &trans, tlm::tlm_phase &phase,
        /*unsigned long long *delay = NULL,*/
        bool isPipelined = false );

    //---------------------------------------------------------
    // ::bTransportStart()
    // ::bTransportRet()
    //
    // This calls split bTransport() ops into an initiation phase and a
    // completion (callback) base. These variations are only used by rawC
    // clients.
    virtual void bTransportStart( tlm::tlm_generic_payload &trans );
    virtual void bTransportRet( tlm::tlm_generic_payload &trans );

    //------------------------------------------
    // Dynamic thread to manage b_transport() calls.
    //
    // ::bTransportDynamic()
    //------------------------------------------

    void bTransportDynamic(
        tlm::tlm_generic_payload *trans /*, unsigned long long *delay*/ );

    //---------------------------------------------------------
    // Accessors
    //---------------------------------------------------------

    static void setDomain( unsigned domain );
    static void setPortNum( unsigned portNum );
    static void setUrl( const char *serverUrl );
    static void setUseSocketManagerThread( unsigned enable );
    static void setUseTcpNoDelay( unsigned enable );
    static void setUseUdp( unsigned enable );
    static void setUseTbxRemoteConnect( unsigned enable );

    static bool isEventSyncMode();

#ifdef ENABLE_SOCKET_LOOPBACK_DIAGNOSTIC // {
    //---------------------------------------------------------
    // Socket loopback diagnostic call         johnS 11-13-2012
    // 
    // ::socketLoopback()
    //
    // This call can be used to test purely the socket connection
    // between the client and server. It is also useful for benchmarking
    // the socket connection performance as compared the performance
    // of sending TLM generic payloads over individual conduits
    // over the socket. The socket connection performance tests
    // the performance of purely the network connection between
    // client and server thus factoring out overhead of communication
    // all the way to the opposite endpoints of the TLM conduit
    // connections.
    //
    // The socket loopback call can told whether it is a read
    // or write test, packet size in bytes, and number of packets.
    //---------------------------------------------------------

    static void socketLoopback(
        bool isWrite, unsigned packetNumBytes, unsigned char *packet );
#endif // } ENABLE_SOCKET_LOOPBACK_DIAGNOSTIC

  protected:

    //---------------------------------------------------------
    // Error Handlers                           johnS 10-1-2012
    //---------------------------------------------------------

    static void errorInvalidClientCall(
        const char *functionName, int line, const char *file )
    {   char messageBuffer[1024];
        sprintf( messageBuffer, "%s: This call can only be used with "
            "SystemC 2.3 clients ! [line #%d of '%s']\n",
            functionName, line, file );
        RAWC_REPORT_FATAL( "XLVIP-FATAL", messageBuffer ); }
};

} // namespace XlTlm

#endif // _XlRemoteTlmConduitPkg_h
