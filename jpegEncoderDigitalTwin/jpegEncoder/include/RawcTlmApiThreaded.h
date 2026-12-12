//============================================================================
// @(#) $Id: RawcTlmApiThreaded.h 171 2018-06-28 13:26:37Z mabdels $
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

#ifndef _RawcTlmApiThreaded_h
#define _RawcTlmApiThreaded_h

#include <stdio.h>
#include <errno.h>
#include <pthread.h>

#ifndef tlm
#define tlm tlm_rawc
#define sc_core sc_core_rawc
#define ENABLE_UNDEF_TLM 1
#endif

#include "XlTlmConduitPkg.h"
#include "RawcTlmApi.h"
#include "XlTimeAnalysis.h"

#ifdef ENABLE_UNDEF_TLM
#undef tlm
#undef sc_core
#endif

//----------------------------------------------------------------------------
// Title: class RawcTlmApiThreaded: TLM fabric raw C pthreaded client portal API
//----------------------------------------------------------------------------

//----------------------------------------------------------------------------
// Group: Introduction
//----------------------------------------------------------------------------

//----------------------------------------------------------------------------
// Topic: Overview
//
// The ~class RawcTlmApiThreaded~ is an API built over the ~RawcTlmApi~ raw C
// client API (see <RawcTlmApi TLM fabric raw C client portal API>). In addition
// to providing the same base capability, this version of the API does two
// things,
//
// - Creates a ~thread safe~ layer over the RawcTlmApi
// - Create a ~yield~ mechanism to allow multiple pthreads to have concurrent
//   overlapping time consuming transactions into the TLM fabric
//
// This API supports a paradigm whereby a given raw C client application can
// be represented as a collection of pthreads that fall into 2 categories,
//
// - exactly one ~main thread~
// - zero or more ~worker pthreads~
//
// In a situation where there is only one main thread, this degenerates down
// to a simple application where there is no need for arbitration among
// different pthreads, nor is there a need for a concern about thread safety
// from the point of view of transactional interactions with the TLM fabric.
//
// In this case it is fine to use the RawcTlmApiThreaded or simply directly
// use the RawcTlmApi.
//
// The interesting case is where there are one or more worker pthreads in play
// in addition to the main thread.
//
// In this case the ~class RawcTlmApiThreaded~ API can be used to allow multiple
// concurrent transactional operations among the main thread and worker
// pthreads.
//
// These operations fall into 3 categories,
//
// - Initiation of transactions to the TLM fabric (i.e. ~TLM initiators~)
// - Receiving of transactions from the TLM fabric via callbacks (i.e. ~TLM
//   targets~)
// - And yield operations to the TLM fabric
//
// The yield operation allows a worker pthread or a main thread to declare,
// "I've done all I need for now, I'll yield until a certain condition becomes
// true".
//
// A typical sequence of operations for a given main thread or worker pthread
// is,
//
// | while( my thread's main purpose in life is still useful )
// |   Initiate one or more WRITE or READ transactions;
// |
// |   while( NOT condition I'm waiting for )
// |     Perform yield operation;
// |
// | Allow myself to die (and if I'm a worker pthread, deregister myself
// | as a yield client).

//----------------------------------------------------------------------------
// Topic: Creating worker pthreads
//
// To create worker pthreads, the standard POSIX ~pthread_create()~ call
// can be used to fork a pthread from either the main thread or any existing
// worker pthread.
//
// However, one requirement of using the ~RawcTlmApiThreaded~ raw C client API
// is that before creating any new worker pthread, that thread must be
// registered as a ~yield client~. This is done with the method,
// ~RawcTlmApiThreaded::registerYieldClient()~.
//
// Conversely, before a worker pthread dies (after its useful purpose in life
// has been served), it must ~deregister itself as a yield client~ using the
// method ~RawcTlmApiThreaded::deregisterYieldClient()~.
// 
// These rules are very simple to follow but not doing so is generally
// guaranteed to result in a deadlock so it is important to follow them.
//
// Here is a code example of the above-described semantics,
//
// - Main thread
//
// |static RawcTlmApi::RawcTlmApiThreaded *session = NULL;
// |
// |void MyRawcApplication::main() {
// |
// |
// |    pthread_t worker1Id, worker2Id;
// |
// |    bool myTerminateCondition = false;
// |    bool myYieldCondition = false;
// |
// |    ...
// |
// |    // First establish connection "session" to remote TLM fabric server by
// |    // creating instance of "class RawcTlmApiThreaded" API:
// |    session = new RawcTlmApi::RawcTlmApiThreaded(
// |        serverUrl.c_str(), domain, portNum );
// |
// |    // Then fork 2 worker threads. Be sure to register each before forking.
// |    session->registerYieldClient();
// |    pthread_create( &worker1Id, NULL, &worker1ThreadWrapper, this );
// |
// |    session->registerYieldClient();
// |    pthread_create( &worker2Id, NULL, &worker1ThreadWrapper, this );
// |
// |    // Now the main thread can go about alternatively sending transactions
// |    // and yielding just as the the worker pthreads can ...
// |
// |    while( myTerminateCondition == false ){
// |
// |        Send transactions (via class RawcTlmInitiatorSocket transport
// |        functions ...
// |        ...
// |        while( !myYieldCondition )
// |            session->yield();
// |        ...
// |    }
// |    printf( "I'm done !\n" );
// |
// |    // Note: No "yield client deregister" op needed since I'm the main
// |    // thread !
// |}
//
// - Worker pthreads, ~worker1~, ~worker2~
//
// |//----------------------------------------------
// |void *worker1ThreadWrapper( void *context ){
// |    MyRawcApplication *me = reinterpret_cast<MyRawcApplication *>(context); 
// |    me->worker1Thread();
// |    return NULL;
// |}
// |
// |void *worker2ThreadWrapper( void *context ){
// |    MyRawcApplication *me = reinterpret_cast<MyRawcApplication *>(context);
// |    me->worker2Thread();
// |    return NULL;
// |}
// |
// |//----------------------------------------------
// |void MyRawcApplication::worker1Thread(){
// |    bool myTerminateCondition = false;
// |    bool myYieldCondition = false
// |    ...
// |    while( myTerminateCondition == false ){
// |
// |        Send transactions (via class RawcTlmInitiatorSocket transport
// |        functions ...
// |        ...
// |        while( !myYieldCondition )
// |            session->yield();
// |        ...
// |    }
// |    printf( "Worker pthread 'worker1Thread()' is done !\n" );
// |
// |    // Don't forget to deregister since I'm a worker pthread !
// |    session->deregisterYieldClient();
// |}
// |
// |//----------------------------------------------
// |void MyRawcApplication::worker2Thread(){
// |    bool myTerminateCondition = false;
// |    bool myYieldCondition = false
// |    ...
// |    while( myTerminateCondition == false ){
// |
// |        Send transactions (via class RawcTlmInitiatorSocket transport
// |        functions ...
// |        ...
// |
// |        while( !myYieldCondition )
// |            session->yield();
// |        ...
// |    }
// |    printf( "Worker pthread 'worker2Thread()' is done !\n" );
// |
// |    // Don't forget to deregister since I'm a worker pthread !
// |    session->deregisterYieldClient();
// |}

//----------------------------------------------------------------------------

//__________________________                                    ______________
// class RawcTlmApiThreaded \__________________________________/ johnS 9-14-18
// class RawcTlmInitiatorSocket
// class RawcTlmTargetSocket
//----------------------------------------------------------------------------

//----------------------------------------------------------------------------
// Topic: RawcTlmApi namespace, typedefs
//
// All data types and classes of the RawcTlmApiThreaded API are enveloped in a
// *namespace RawcTlmApi*.
//----------------------------------------------------------------------------

// (begin inline source)

namespace RawcTlmApi {

typedef void (*RawcTlmBTransportCallbackType)(
    tlm_rawc::tlm_generic_payload &trans,
                           // Input/output: TLM generic payload transaction
    void *context );       // Input: Context pointer for callback function.

typedef tlm_rawc::tlm_sync_enum (*RawcTlmNbTransportCallbackType)(
    tlm_rawc::tlm_generic_payload &trans,
                           // Input/output: TLM generic payload transaction
    tlm_rawc::tlm_phase &phase, // Input/output: Transaction phase.
    void *context );       // Input: Context pointer for callback function.

// Generic semaphore struct for use with pthread_cond_signal()/
// pthread_cond_wait() interactions.
typedef struct {
    pthread_mutex_t lock;
    pthread_cond_t cond;
    int condition;
} RawcTlmThreadSemaphoreType;

// (end inline source)

//----------------------------------------------------------------------------
// Topic: Semantics of callbacks to allow targets to receive transactions
//
// For clients of the RAWC TLM API that wish to receive transactions from
// a channel, callbacks are used.
//
// As can be seen above, callback function types are declared for use with the
// blocking and non-blocking transport callback registration API functions,
// *::registerBTransportCallback()*, *::registerNbTransportFwCallback()*, and
// *::registerNbTransportBwCallback()* methods.
//
// The callbacks are typically registered with the channel at init-time.
//
// Simply put, whenever the channel receives a transaction from the peer
// (server) side, it calls the registered callback function in the client
// to ensure that the transaction is processed.
//
// In the AXI case study to follow, RAWC TLM API target clients can process
// the bus transactions arriving in the AXI slave ~pass-through~ transactor
// on the HDL-side. The transactor forms TLM GP transaction objects, sends
// them to the channel, and the client-side infrastructure will ensure that
// the target's registered callback will be called.
//----------------------------------------------------------------------------

//__________________________                                    ______________
// class RawcTlmApiThreaded \__________________________________/ johnS 9-14-18
//----------------------------------------------------------------------------

//----------------------------------------------------------------------------
// Topic: class RawcTlmApiThreaded: Thread-safe pthread wrapper for RawcTlmApi
//
// This class can be instantiated as a singleton that serves as the session
// wrapper for RawcTlmApi. It provides the ~thread-safe~ infrastructure around
// the core RawcTlmApi.
//----------------------------------------------------------------------------

class RawcTlmApiThreaded {

  private:
    RawcTlmApi::RawcSessionHandle dSessionHandle;

    // Mutex to protect the RawcTlmApi since it is not itself thread-safe.
    pthread_mutex_t dRawcTlmApiMutex;
    RawcTlmThreadSemaphoreType dYieldCompleteEvent;
    int dNumYieldClients;
    int dNumYields;
    int dNumCompletedSlaveYields;
    int dNumClientDeregisterRequests;

//  static void timeAdvanceAlarmCallback( void *context );

  public:
      XlTimeAnalysis* dTimeAnalysis;

    //------------------------------------------------------------------------
    // Method: ::RawcTlmApiThreaded() constructor/destructor
    //
    // The constructor will open a raw C TLM client session that connects to the
    // TLM FabricServer and the destructor will terminate it.
    //
    // As with all TLM fabric client types, the network socket domain (AF_UNIX
    // or AF_INET) can be specified along with the network port number.
    //
    // The session can be given a distinct name, time server conduit name, and
    // reset server conduit name. This allows multiple "raw C" clients that
    // utilize the TLM ~FabricServer~ to create distinct client names and
    // time and reset server connections to support independent synchronization
    // operations across multiple clients.

    // (begin inline source)
    RawcTlmApiThreaded( const char *serverUrl,
        unsigned domain, unsigned portNum,
        const char *sessionName = NULL,
        const char *timeAdvancerConduitName = NULL,
        const char *resetGeneratorConduitName = NULL );

    ~RawcTlmApiThreaded();
    // (end inline source)

    //----------------------------------------------------------
    // Topic: Event synchronization API functions
    //
    // To support event synchronization there are 3 primary methods that are
    // defined in the RawcTlmApi,
    //
    // | void registerYieldClient();
    // | void deregisterYieldClient();
    // | void yield();
    //
    // First a dedicated pthread whose job it is to yield to the TLM
    // FabricServer until a target condition is detected must register itself
    // as a ~yield client~ to the RawcTlmApi infrastructure. This can be done
    // by simply calling *::registerYieldClient()*.
    //
    // If, at some point in the simulation, the time comes that thread wants to
    // terminate its role as a yield client it can deregister itself by calling
    // *::deregisterYieldClient()*.
    //
    // And finally in order to actually perform the yield operation the yield
    // client thread can simply call *::yield()*.
    //
    // This is the primary method that facilitates the ~event sync~ methodology.
    // A pthreaded client can execute a loop that alternately checks if a
    // condition is true and calls *::yield()* if it is not. That will sync the
    // thread to the "event" in which the condition becomes true. See the
    // section <Creating worker pthreads> above for more about how this is
    // used.
    //
    // The condition variable itself is generally asserted in the
    // *nb_transport_bw()* callback of the same initiator socket or in the
    // *nb_transport_fw()* callback of a different target socket.

    void registerYieldClient();
    void deregisterYieldClient();
    void yield();

    //----------------------------------------------------------
    // Topic: Inhibiting normal synchrounous yields back from fabric server
    // 
    // An advanced usage of the RawcTlm client is to instruct the fabric server
    // to inhibit normal synchronous yields that come back to this client
    // in any yield cycle in which TLM GP traffic has been sent to this client.
    //
    // This can happen for fully asynchronous clients that only with to be
    // yielded to from the fabric server when async notifies occur and never
    // otherwise.
    //
    // In order to enable this feature the function call inhibitServerYield()
    // can be made by any RawcTlm client just prior to it's calling the
    // ::yield function, for example,
    //
    // dSession->inhibitServerYield();  # Set flag indicating FabricServer is
    //                                  # NOT to yield back to this client
    //                                  # after it has sent normal TLM GP
    //                                  # traffic.
    // dSession->yield();               # Now yield back to FabricServer

    void inhibitServerYield();

    //----------------------------------------------------------
    // Method: ::waitForReset()
    //
    // Block calling pthread until reset has occurred on TLM FabricServer side.

    // (begin inline source)
    void waitForReset();
    // (end inline source)

    //----------------------------------------------------------
    // Method: ::advanceNs()
    //
    // Block the calling pthread until the indicated mount of simulation time
    // has passed in the TLM FabricServer.
    //
    // This function has special support for allowing multiple overlapping time
    // advancement requests from potentially multiple threads.
    //----------------------------------------------------------

    // (begin inline source)
    void advanceNs( unsigned long long numNs );
    // (end inline source)

    //----------------------------------------------------------
    // Method: ::asyncNotify()
    //
    // This is the client-side function to do an asynchronous notification to
    // the TLM FabricServer. Such notifications can come at any arbitrary wall
    // clock time (not necessarily associated with any particular simulation
    // time) and can come from any TLM fabric RawcTlm client.
    //
    // The effect is to send a special message over a dedicated async notify
    // sideband channel to the FabricServer which then causes it to utilize the
    // IEEE 1666 async_request_update() feature of the SystemC kernel to force
    // it to transition into the next update phase of the current simulation
    // cycle regardless of whether or not other events are scheduled.
    //
    // Such a notification, in turn, forces the FabricServer to yield back to
    // the client that is requesting the notification in the first place, thus
    // allowing the client to act on the notification just as it would with any
    // normal yield to back to itself.
    //
    // Effectively this exports the SystemC IEEE 1666 async_request_update()
    // feature across the TLM fabric to any RawcTlm client that wants to
    // request async notification.
    //
    // CAUTION: Use of this feature can result in non-deterministic behavior of
    // a simulation due to the fact that async notify requests can come at any
    // arbitrary simulation time and this can affect the predictability and
    // repeatability of simulation timestamps in the simulation. Thus this can
    // break the normally strictly enforced determinism of the TLM fabric.
    //
    // Therefore, by default the async notify feature is disabled. It is only
    // enabled with a runtime environment setting specified as follows,
    //
    // setenv XL_TLM_ENABLE_ASYNC_NOTIFY yes # For csh users
    // export XL_TLM_ENABLE_ASYNC_NOTIFY=yes # For bash users
    //
    // Without this ENV setting attempts to call the ::asyncNofity() function
    // will result in a fatal error.
    //---------------------------------------------------------

    // (begin inline source)
    void asyncNotify();
    // (end inline source)

    //----------------------------------------------------------
    // ::lock()
    // ::unlock()
    //
    // Mutex lock/unlock the RawcTlmApi

    void lock(){ pthread_mutex_lock( &dRawcTlmApiMutex ); }
    void unlock(){ pthread_mutex_unlock( &dRawcTlmApiMutex ); }

    friend class RawcTlmTargetSocket;

  private:
    void bTransportDynamicWaitForActivation();

    //---------------------------------------------------------
    // Error handlers
    //---------------------------------------------------------

    void errorInvalidNumYieldClients( const char *functionName,
        int line, const char *file )
    {   fprintf( stdout, "RAWC-FATAL " "%s: Invalid attempt to deregister "
            "a yield client. Number of yield clients is already at the "
            "minimum of 1 [line #%d of '%s']\n",
            functionName, line, file ); }
};

//______________________________                               _______________
// class RawcTlmInitiatorSocket \_____________________________/ johnS 10-13-18

//----------------------------------------------------------------------------
// Topic: class RawcTlmInitiatorSocket: Initiator of transactions
//
// Initiation of transactions is a well documented concept in the TLM-2.0
// standard in which an ~initiator~ issues the WRITE or READ transaction
// using the TLM ~blocking transport function~, *b_transport()* or
// the ~non-blocking forward transport function~, *nb_transport_fw()*.
//
// Raw C pthreaded initiator sockets are created as instances of ~class
// RawcTlmInitiatorSocket~ documented below. Specifically in that class
// these functions are handled with the following API methods,
//
// - *bTransport()*
// - *nbTransportFw()*
//
// Note that these functions are named slightly differently than their
// SystemC TLM-2.0 counterparts to emphasize that the ~RawcTlmApiThreaded~
// API is not itself a compliant SystemC TLM-2.0 application but rather
// a raw C application that follows TLM-2 semantics.
//
// Additionally this class allows the registration of a callback function that
// is called when the peer target socket calls *nb_transport_bw()*.
//----------------------------------------------------------------------------

class RawcTlmInitiatorSocket
    : public XlTlm::XlTlmTargetConduit<RawcTlmInitiatorSocket>
{
  private:
    RawcTlmApiThreaded *dSession;
    void *dClientContext;
    RawcTlmNbTransportCallbackType dClientNbTransportCallback;
    int dIsBTransportInProgress;
    tlm_rawc::tlm_generic_payload *dBTransportTrans;
    tlm_rawc::tlm_response_status dCompletionStatus;

  public:
    //------------------------------------------------------------------------
    // Method: ::RawcTlmInitiatorSocket() constructor/destructor
    //
    // The constructor creates a TLM initiator socket. It is given a session
    // handle representing the RawcTlmApi client session.

    // (begin inline source)
    RawcTlmInitiatorSocket( RawcTlmApiThreaded *session );
    ~RawcTlmInitiatorSocket();
    // (end inline source)

    //------------------------------------------------------------------------
    // Method: ::connect()
    //
    // Create a client-side connection to a named transaction channel. This is
    // the RawcTlmApi equivalent to its SystemC UVM-Connect *uvmc_connect()*
    // counterpart and has similar semantics.

    // (begin inline source)
    virtual void connect( const char *conduitId );
    // (end inline source)

    //----------------------------------------------------------
    // Method: ::registerNbTransportBwCallback()
    //
    // This method supports registration of callback function that is called
    // when the peer target socket calls *nb_transport_bw()*.

    // (begin inline source)
    void registerNbTransportBwCallback(
        void *clientContext,    // Input: Context of API client object.
        RawcTlmNbTransportCallbackType callback );
                                // Input: callback function.
    // (end inline source)

    //----------------------------------------------------------
    // Method: ::yield()
    //
    // This is the primary method that faciliates the ~event sync~ methodology.
    //
    // See explanation of this function in the section <Event synchronization
    // API functions> above.
    //
    // In this case the *::yield()* method called in the initiator socket is
    // passed through to the session *RawcTlmApiThreaded::yield()* method
    // described above.

    // (begin inline source)
    void yield();
    // (end inline source)

    //----------------------------------------------------------
    // Topic: Blocking and non-blocking transport calls
    //
    // ::bTransport()
    // ::nbTransportFw()
    //
    // Initiators can send transactions to a channel using the ~blocking
    // transport~ (*bTransport()*) call or the ~non-blocking transport forward
    // path~ (*nbTransportFw()*) call.
    //
    // The blocking transport call is the easiest to use as it handles the
    // entire round trip transaction and only returns once it is complete.
    //
    // This type of usage is often referred to as a ~2-phase transaction~.
    //
    // Targets can send response transactions back to a channel's initiator
    // socket using the ~non-blocking transport backward path~
    // (*::nbTransportBw()*) call.
    //
    // Usage of the non-blocking transports is often referred to as a ~4-phase
    // transaction~ as it pertains to the following 4 phases,
    //
    // | BEGIN_REQ, END_REQ, BEGIN_RESP, END_RESP
    //
    // Please see detailed documentation about the IEEE 1666 TLM-2.0 standard
    // for more information about these calls. In addition, in the UVM-Connect
    // package there is also a ~TLM primer~ document that gives a nice overview.
    //------------------------------------------------------------------------

    // (begin inline source)
    void bTransport( tlm_rawc::tlm_generic_payload &trans
         /*, unsigned long long *delay = NULL*/ );
    tlm_rawc::tlm_sync_enum nbTransportFw(
        tlm_rawc::tlm_generic_payload &trans, tlm_rawc::tlm_phase &phase,
        /*unsigned long long *delay = NULL,*/
        bool isPipelined = false );
    // (end inline source)

  private:
    tlm_rawc::tlm_sync_enum nbTransportBwCallback(
        tlm_rawc::tlm_generic_payload &trans, tlm_rawc::tlm_phase &phase );
    void bTransportRetCallback( tlm_rawc::tlm_generic_payload &trans );
};

//___________________________                                  _______________
// class RawcTlmTargetSocket \________________________________/ johnS 10-13-18
//----------------------------------------------------------------------------

//----------------------------------------------------------------------------
// Topic: class RawcTlmTargetSocket: Target of transactions
//
// Raw C pthreaded target sockets are created as instances of ~class
// RawcTlmTargetSocket~ documented below. Specifically in this class the
// responses to initiated transactions can be sent by calling the following
// API method,
//
// - *nbTransportBw()*
//
// Note that these functions are named slightly differently than their
// SystemC TLM-2.0 counterparts to emphasize that the ~RawcTlmApiThreaded~
// API is not itself a compliant SystemC TLM-2.0 application but rather
// a raw C application that follows TLM-2 semantics.
//
// Additionally this class allows the registration of *b_transport()* or
// *nb_transport_fw()* "callbacks" that get called when TLM GPs arrive from
// the initiator peer socket on the ~FabricServer~ side to be processed by a
// raw C pthreaded client.
//----------------------------------------------------------------------------

class RawcTlmTargetSocket
    : public XlTlm::XlTlmInitiatorConduit<RawcTlmTargetSocket>
{
  private:
    RawcTlmApiThreaded *dSession;
    void *dClientContext;
    RawcTlmBTransportCallbackType dClientBTransportCallback;
    RawcTlmNbTransportCallbackType dClientNbTransportCallback;

    tlm_rawc::tlm_generic_payload *dNewTrans;
    RawcTlmThreadSemaphoreType dActivateCompleteEvent;

  public:
    //------------------------------------------------------------------------
    // Method: ::RawcTlmTargetSocket() constructor/destructor
    //
    // The constructor creates a TLM target socket. It is given a session
    // handle representing the RawcTlmApi client session.

    // (begin inline source)
    RawcTlmTargetSocket( RawcTlmApiThreaded *session );
    ~RawcTlmTargetSocket();
    // (end inline source)

    //------------------------------------------------------------------------
    // Method: ::connect()
    //
    // Create a client-side connection to a named transaction channel. This is
    // the RawcTlmApi equivalent to its SystemC UVM-Connect *uvmc_connect()*
    // counterpart and has similar semantics.

    // (begin inline source)
    virtual void connect( const char *conduitId );
    // (end inline source)

    //----------------------------------------------------------
    // Method: ::registerBTransportCallback()
    //
    // This method supports registration of callback function that is called
    // when the peer initiator socket calls *b_transport()*.

    // (begin inline source)
    void registerBTransportCallback(
        void *clientContext,      // Input: Context of API client object.
        RawcTlmBTransportCallbackType callback ); // Input: callback function.
    // (end inline source)

    //----------------------------------------------------------
    // Method: ::registerNbTransportFwCallback()
    //
    // This method supports registration of callback function that is called
    // when the peer initiator socket calls *nb_transport_fw()*.

    // (begin inline source)
    void registerNbTransportFwCallback(
        void *clientContext,      // Input: Context of API client object.
        RawcTlmNbTransportCallbackType callback ); // Input: callback function.
    // (end inline source)

    //----------------------------------------------------------
    // Method ::nbTransportBw()
    //
    // Targets can send response transactions to a channel using the
    // ~non-blocking transport backward path~ (*nbTransportBw()*) call.
    //
    // These response transactions are sent back to the peer initiator socket
    // to execute the BEGIN_RESP and END_RESP phases of the TLM-2.0 4-phase
    // base protocol.
    //
    // Please see detailed documentation about the IEEE 1666 TLM-2.0 standard
    // for more information about these calls. In addition, in the UVM-Connect
    // package there is also a ~TLM primer~ document that gives a nice overview.

    // (begin inline source)
    tlm_rawc::tlm_sync_enum nbTransportBw(
        tlm_rawc::tlm_generic_payload &trans, tlm_rawc::tlm_phase &phase,
        /*unsigned long long *delay = NULL,*/
        bool isPipelined = false );
    // (end inline source)

  friend tlm_rawc::tlm_sync_enum RawcTlmNbTransportCallback(
    RawcTlmApi::RawcChannelHandle channel,
    tlm_rawc::tlm_generic_payload &trans,
    tlm_rawc::tlm_phase &phase, void *context );

  private:
    static void *bTransportDynamicThread( void* context );
    void bTransportCallback( tlm_rawc::tlm_generic_payload &trans );
    tlm_rawc::tlm_sync_enum nbTransportFwCallback(
        tlm_rawc::tlm_generic_payload &trans, tlm_rawc::tlm_phase &phase );
    void bTransportDynamic();
};

} // namespace RawcTlmApi

#endif // _RawcTlmApiThreaded_h
