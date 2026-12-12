//============================================================================
// @(#) $Id: RawcTlmApi.h 2012 2021-12-11 02:18:16Z jstickle $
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

#ifndef _RawcTlmApi_h_
#define _RawcTlmApi_h_

#include <string>
#include "tlm_rawc/tlm.h"

#ifdef _WIN32
//#include <WinSock2.h>
//markma:20Sep2020 - updated for mingw
#include <winsock.h>
#else
#include <sys/socket.h>
#include <arpa/inet.h>
#endif

using std::string;

//----------------------------------------------------------------------------
// Title: RawcTlmApi TLM fabric raw C client portal API
//----------------------------------------------------------------------------

//----------------------------------------------------------------------------
// Group: Introduction
//----------------------------------------------------------------------------

//----------------------------------------------------------------------------
// Topic: Overview
//
// This section describes a generic TLM API called the ~RAWC TLM API~ that can
// be used by a remote client application to access named ~TLM fabric~
// transaction interface channels or "portals" to transactor models running in
// an emulator or in a SystemVerilog simulator.
//
// The API follows the semantics of the IEEE 1666 SystemC TLM-2.0 standard in
// terms of allowing creation of ~initiator~ and ~target~ sockets to establish
// channels for communication of transactions across the TLM fabric backplane
//  based on the ~TLM generic payload (TLM GP)~.
//
// The API is intentionally designed as strictly a function based API that is
// agnostic as to whether the application is a full blown TLM based SystemC
// application or simply a ~raw C~ application and whether the application is a
// remote client program or an application model that is locally linked to the
// simulator engine (or emulator) which is running the SystemVerilog RTL
// portion of the design. Both types of application use models are supported
// and can use the same API.
//
// The API is also ~thread neutral~ in the sense that it can be adapted to any
// type of ~threading system~ such as pthreads or others.
//
// The API itself is thinly layered over a ~TLM fabric~ based infrastructure
// that uses components based on the SystemC and UVM TLM-2 standard.
//
// The ~RAWC TLM API~ is divided into the following categories of functions,
//
// - API calls to open and close session
// - API calls to sync on reset and advance time
// - API call to connect to transaction channels
// - API calls to send transactions to a channel
// - API calls to register callbacks to receive transactions
//
// An RAWC TLM API session is opened once. If it is a remote client session,
// this is where the single ~client <-> server~ network connection is
// established.
//
// Once a session is opened, at init-time all channels over which transaction
// communications are desired must be created. Each channel is identified with
// a ~connection ID~ string and a handle to that channel is returned. The
// connection ID string identifies the a peer connection on the server side
// to which the client side should bind. That is, if both sides specify the
// same connect ID, then a ~rendezvous binding~ will automatically occur.
//
// There can be any number of transaction channels created for any given
// session.
//
// Channels can be either ~initiator channels~ on which the API client can
// initiate transactions. Or they can be ~target channels~ on which the API
// client can register callbacks to receive transactions initiated from
// the peer (server) side of the connection.
//
// Initiators and targets closely follow TLM semantics as per the IEEE 1666
// SystemC TLM-2.0 standard. In fact the transaction data type used to carry
// transaction payloads is intentionally chosen to be the ~TLM generic payload~
// (TLM GP), a.k.a. *class tlm_generic_payload* itself.
//
// The ~RawcTlmApi~ uses a variation of the TLM interfacing classes called
// ~tlm-lite~ which is an alternate variation of the full set of IEEE 1666
// TLM-2.0 classes (defined in ~tlm.h~) that is not rooted in SystemC itself
// and therefore does not require an underlying SystemC kernel to be
// functional.
//
// The API has special support for allowing multiple overlapping time
// advancement requests from potentially multiple threads. In order to be
// ~thread neutral~, the time advancement API mechanism uses the concept of
// ~alarm callbacks~. The idea is that the client code can set an "alarm" to
// go off after the lapsing of a certain amount of time, after which a
// registered callback is called. This provides the basic mechanisms to support
// overlapping time advancement operations from ~pthreads~ based raw C client
// threading systems, or, for that matter, any other type of threading system.
// See the function description for ~rawcAdvanceTimeNs()~ below for more details.
//----------------------------------------------------------------------------

//----------------------------------------------------------------------------
// Topic: Declaration prefixes
//
// The RAWC TLM API is designed to also be portable to WinPC platforms and the
// library must be made available as a DLL. As such special __declspec()
// directives are required for each function that is required to be
// exported from the DLL. These directives are specific to WinPC 
// ~Visual Studio C++~ build platforms and are not required otherwise.
//
// The RAWC_TLM_API macro below is defined accordingly and is placed as
// a prefix to each function in the API specification to follow.
//----------------------------------------------------------------------------

// (begin inline source)

#ifdef _WIN32

#ifdef NET_GPU_EXPORTS
#define RAWC_TLM_API __declspec(dllexport)
#else
#define RAWC_TLM_API __declspec(dllimport)
#endif // NET_GPU_EXPORTS

#else // _WIN32
#define RAWC_TLM_API
#endif // _WIN32

#define RAWC_TLM_API_VERSION 1

// (end inline source)

//----------------------------------------------------------------------------
// Topic: RawcTlmApi namespace, typedefs
//
// All API functions have C++ linkeage and are enveloped in a
// *namespace RawcTlmApi*.
//
// Generally each function must take either a session handle or a specific
// connection handle. These handles are returned when either a session is
// open or a transaction channel connection is created respectively.
//
// Additionally a callback function type is declared for use with the
// blocking and non-blocking transport callback registration API functions,
// *rawcRegisterBTransport()*, *rawcRegisterNbTransportFw()* and
// *rawcRegisterNbTransportBw()* defined in the section, <Semantics of
// callbacks to allow targets to receive transactions>.
//
// And a special callback function type is declared for use with time advance
// alarms. See the description for *rawcAdvanceTimeNs()* for more details.
//----------------------------------------------------------------------------

// (begin inline source)

namespace RawcTlmApi {

typedef void *RawcSessionHandle;
typedef void *RawcChannelHandle;

typedef void (*RawcBTransportCallbackType)(
    RawcChannelHandle channel,   // Input: Handle of channel to use.
    tlm_rawc::tlm_generic_payload &trans,
                                // Input/output: TLM generic payload transaction
    void *context );            // Input: Context pointer for callback function.

typedef tlm_rawc::tlm_sync_enum (*RawcNbTransportCallbackType)(
    RawcChannelHandle channel,   // Input: Handle of channel to use.
    tlm_rawc::tlm_generic_payload &trans,
                                // Input/output: TLM generic payload transaction
    tlm_rawc::tlm_phase &phase,      // Input/output: Transaction phase.
    void *context );            // Input: Context pointer for callback function.

typedef void (*RawcAlarmCallbackType)(
    void *context );            // Input: Context pointer for callback function.

// (end inline source)

//----------------------------------------------------------------------------
// Topic: Error handling
//
// To simplify the semantics of using the API calls, all error handling is
// done using special error struct defined below. Each function in the API
// takes a pointer to this struct as the last argument.
//
// The pointer defaults to NULL so it does not need to be specified.
//
// If specified, the information in the struct is filled out if an error
// occurs. If not specified, standard C++ catch/throw mechanisms are
// deployed. Either way a message is formed describing the nature of the
// error.
//----------------------------------------------------------------------------

// (begin inline source)

struct RawcError {
    string errorMessage;
    int errors;  // Error counter. This value is incremented from the value
                 // passed in. Callers can thus know if an error occured by
                 // comparing the value returned to that passed in.
    RawcError() : errors( 0 ) {}
};

// (end inline source)

//----------------------------------------------------------------------------
// Group: API calls to open and close session
//
// - rawcOpenSession()
// - rawcOpenClose()
//----------------------------------------------------------------------------

//----------------------------------------------------------------------------
// Function: rawcOpenSession()
//
// Open a sesssion.
//
// Return: ~RawcSessionHandle~ denoting the session itself. The value NULL
// is returned if the session failed to be opened.
//----------------------------------------------------------------------------

// (begin inline source)

RAWC_TLM_API RawcSessionHandle rawcOpenSession(
    const char *sessionName,  // Input: Session name.
    const char *host,         // Input: Network host name of
                              //        session peer (server)process.
    int domain = AF_UNIX,     // Input: Network domain
    int ipPort = 50101,       // Input: Network port number for connection to
                              //        session peer (server) process
    RawcError *error = NULL ); // Input/output: Error object

// (end inline source)

// Special variation used only for internal purposes by the RawcTlmApiThreaded
// class constructor. This allows explicit specification of the ID of a
// conduitId  to a "reset server" on the TLM fabric side.
RAWC_TLM_API RawcSessionHandle rawcOpenSession(
    const char *sessionName,  // Input: Session name.
    const char *resetGeneratorConduitName,
    const char *host,         // Input: Network host name of
                              //        session peer (server)process.
    int domain = AF_UNIX,     // Input: Network domain
    int ipPort = 50101,       // Input: Network port number for connection to
                              //        session peer (server) process
    RawcError *error = NULL ); // Input/output: Error object

//----------------------------------------------------------------------------
// Function: rawcCloseSession()
//
// Close a sesssion.
//----------------------------------------------------------------------------

// (begin inline source)

RAWC_TLM_API void rawcCloseSession(
    RawcSessionHandle session, // Input: Handle of session to close.
    int keepServerAlive,      // Input: Flag indicating whether to keep server
    RawcError *error = NULL ); // Input/output: Error object

// (end inline source)

//----------------------------------------------------------------------------
// Group: API calls to sync on reset and advance time
//
// - rawcReset()
// - rawcAdvanceClocks()
// - rawcAdvanceTimeNs()
//----------------------------------------------------------------------------

//----------------------------------------------------------------------------
// Function: rawcReset()
//
// Block until reset has occured on HDL-side.
//----------------------------------------------------------------------------

// (begin inline source)

RAWC_TLM_API void rawcReset(
    RawcSessionHandle session, // Input: Handle of session to use.
    RawcError *error = NULL ); // Input/output: Error object

// (end inline source)

//----------------------------------------------------------------------------
// Function: rawcAdvanceClocks()
//
// Block until specified number of clocks have advanced.
//----------------------------------------------------------------------------

// (begin inline source)

RAWC_TLM_API void rawcAdvanceClocks(
    RawcSessionHandle session, // Input: Handle of session to use.
    int numClocks,            // Input: Number of clocks to advance.
    RawcError *error = NULL ); // Input/output: Error object

// (end inline source)

//----------------------------------------------------------------------------
// Function: rawcAdvanceTimeNs()
//
// Register for an alarm callback to fire after the specified time advance.
//
// This function has special support for allowing multiple overlapping time
// advancement requests from potentially multiple threads. In order to be
// ~thread neutral~, the time advancement API mechanism uses the concept of
// ~alarm callbacks~. The idea is that the client code can set an "alarm" to
// go off after the lapsing of a certain amount of time, after which a
// registered callback is called. This provides the basic mechanisms to support
// overlapping time advancement operations from ~pthreads~ based raw C client
// threading systems, or, for that matter, any other type of threading system.
//----------------------------------------------------------------------------

// (begin inline source)

RAWC_TLM_API void rawcAdvanceTimeNs(
    RawcSessionHandle session, // Input: Handle of session to use.
    unsigned long long numNs, // Input: Number of nano-seconds to advance
                              //   before alarm fires and callback is called.
    void *clientContext=NULL, // Input: Context of API client object.
    RawcAlarmCallbackType callback=NULL, // Input: Alarm callback function.
    RawcError *error = NULL ); // Input/output: Error object

// (end inline source)

//----------------------------------------------------------------------------
// Group: API call to connect to transaction channels
//----------------------------------------------------------------------------

//----------------------------------------------------------------------------
// Function: rawcConnect()
//
// Create a client-side connection to a named transaction channel.
//
// Specify whether to create an initiator connection or a target connection.
//
// Return: ~RawcChannelHandle~ denoting the channel itself. The value NULL is
// returned if the channel failed to be opened.
//----------------------------------------------------------------------------

// (begin inline source)

RAWC_TLM_API RawcChannelHandle rawcConnect(
    RawcSessionHandle session, // Input: Handle of session to use.
    const char *peerId,       // Input: Id of server-side endpoint to which
                              //        this this channel is being
                              //        established.
    int imAnInitiator=1,      // Input: Flag indicating local client is an
                              //        initiator or target.
    RawcError *error = NULL ); // Input/output: Error object

// (end inline source)

//----------------------------------------------------------------------------
// Group: API calls to send transactions to a channel
//----------------------------------------------------------------------------

//----------------------------------------------------------------------------
// Topic: Blocking and non-blocking transport calls
//
// Initiators can send request transactions to a channel using the ~blocking
// transport~ (*rawcBTransport()*) call or the ~non-blocking transport forward
// path~ (*rawcNbTransportFw()*) call.
//
// The blocking transport call is the easiest to use as it handles the
// entire round trip transaction and only returns once it is complete.
//
// This type of usage is often referred to as a ~2-phase transaction~.
//
// Targets can send response transactions to a channel using the ~non-blocking
// transport backward path~ (*rawcNbTransportBw()*) call.
//
// Usage of the non-blocking transports is often referred to as a ~4-phase
// transaction~ as it pertains to the following 4 phases,
//
// | BEGIN_REQ, END_REQ, BEGIN_RESP, END_RESP
//
// Please see detailed documentation about the TLM-2.0 standard for more
// information about these calls. In addition, in the UVM-Connect package
// there is also a ~TLM primer~ document that gives a nice overview.
//----------------------------------------------------------------------------

//----------------------------------------------------------------------------
// Function: rawcBTransport()
//
// This call can only be called by an initiator and will send a transaction
// request to the target and block until receiving the transaction response.
//----------------------------------------------------------------------------

// (begin inline source)

RAWC_TLM_API void rawcBTransport(
    RawcChannelHandle channel,   // Input: Handle of channel to use.
    tlm_rawc::tlm_generic_payload &trans,
                                // Input/output: TLM generic payload transaction
    RawcError *error = NULL );   // Input/output: Error object

// (end inline source)

//----------------------------------------------------------------------------
// Function: rawcNbTransportFw()
//
// This call can only be called by an _initiator_ to initiate a transaction
// _request_ to the _target_ but will not block for the response. The request
// travels along the _forward path_ of the channel to the target.
//----------------------------------------------------------------------------

// (begin inline source)

RAWC_TLM_API tlm_rawc::tlm_sync_enum rawcNbTransportFw(
    RawcChannelHandle channel,   // Input: Handle of channel to use.
    tlm_rawc::tlm_generic_payload &trans,
                                // Input/output: TLM generic payload transaction
    tlm_rawc::tlm_phase &phase,      // Input/output: Transaction phase.
    RawcError *error = NULL );   // Input/output: Error object

// (end inline source)

//----------------------------------------------------------------------------
// Function: rawcNbTransportBw()
//
// This call can only be called by a _target_ to send a transaction _response_
// to the _initiator_. The response travels along the _backward path_ of the
// channel to the initiator.
//----------------------------------------------------------------------------

// (begin inline source)

RAWC_TLM_API tlm_rawc::tlm_sync_enum rawcNbTransportBw(
    RawcChannelHandle channel,   // Input: Handle of channel to use.
    tlm_rawc::tlm_generic_payload &trans,
                                // Input/output: TLM generic payload transaction
    tlm_rawc::tlm_phase &phase,      // Input/output: Transaction phase.
    RawcError *error = NULL );   // Input/output: Error object

// (end inline source)

//----------------------------------------------------------------------------
// Group: API calls to register callbacks to receive transactions
//----------------------------------------------------------------------------

//----------------------------------------------------------------------------
// Topic: Semantics of callbacks to allow targets to receive transactions
//
// For clients of the RAWC TLM API that wish to receive transactions from
// a channel, callbacks are used.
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

//----------------------------------------------------------------------------
// Function: rawcRegisterBTransport()
//
// This call can be used to allow a _target_ client to register with the
// channel, a callback to its _blocking transport_ path function.
//----------------------------------------------------------------------------

// (begin inline source)

RAWC_TLM_API void rawcRegisterBTransport(
    RawcChannelHandle channel, // Input: Handle of channel to use.
    void *clientContext,      // Input: Context of API client object.
    RawcBTransportCallbackType callback, // Input: callback function.
    RawcError *error = NULL ); // Input/output: Error object

// (end inline source)

//----------------------------------------------------------------------------
// Function: rawcRegisterNbTransportFw()
//
// This call can be used to allow a _target_ client to register with the
// channel, a callback to its _non-blocking transport forward_ path function.
//----------------------------------------------------------------------------

// (begin inline source)

RAWC_TLM_API void rawcRegisterNbTransportFw(
    RawcChannelHandle channel, // Input: Handle of channel to use.
    void *clientContext,      // Input: Context of API client object.
    RawcNbTransportCallbackType callback, // Input: callback function.
    RawcError *error = NULL ); // Input/output: Error object

// (end inline source)

//----------------------------------------------------------------------------
// Function: rawcRegisterNbTransportBw()
//
// This call can be used to allow an _initiator_ client to register with the
// channel, a callback to its _non-blocking transport backward_ path function.
//----------------------------------------------------------------------------

// (begin inline source)

RAWC_TLM_API void rawcRegisterNbTransportBw(
    RawcChannelHandle channel, // Input: Handle of channel to use.
    void *clientContext,      // Input: Context of API client object.
    RawcNbTransportCallbackType callback, // Input: callback function.
    RawcError *error = NULL ); // Input/output: Error object

// (end inline source)

} // namespace RawcTlmApi

#endif // _RawcTlmApi_h_
