//============================================================================
// @(#) $Id: XlTlmConduitBasePkg.h 2013 2022-05-08 06:17:20Z jstickle $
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

#ifndef _XlTlmConduitBasePkg_h
#define _XlTlmConduitBasePkg_h

#include <stdio.h>
#include <string>
#include "svdpi.h"

#include "uvmc_xl_config.h"

#include "XlTransportConduitBase.h"

#if defined(_WIN32) && !defined(__MINGW32__)
// Put this in for MSFT DLL import/export support
#ifdef XL_TLM_MS_DLL_EXPORTS
#define XL_TLM_MS_DECLSPEC __declspec(dllexport)
#else
#define XL_TLM_MS_DECLSPEC __declspec(dllimport)
#endif // XL_TLM_MS_DLL_EXPORTS

#else // _WIN32
#define XL_TLM_MS_DECLSPEC
#endif // _WIN32

// An alternate TLM namespace is used for all TLM fabric remote client APIs.
// This is to allow a remote client "raw C" TLM fabric connection infrastructure
// to coexist with an OSCI TLM application that is linked with the remote
// client.
//
// Using the alternate TLM namespace in the TLM fabric infrastructure avoids
// symbol clash issues that may arise when using different versions of
// SystemC and TLM in the user application.
//
// It is possible to use a special version of the remote TLM fabric
// client library (lib_remote/$(XL_BUILD_PLATFORM)/osci/*.so) that uses
// direct OSCI or Vista tlm structs. In this case, the XL_TLM_REMOTE_SYSC_CLIENT
// directive should be defined when compiling the application.

// See #ifdef XL_TLM_REMOTE_CLIENT at the begining of XlTlmConduitPkg.h
// for what the above comments apply to.

// The classes defined in this package are part of the XlVip namespace
// which is a namespace for XL-VIP open-kit classes that use the SystemC
// TLM-2.0 methodology.

namespace XlTlm {

//________________________                                    ________________
// class XlTlmConduitBase \__________________________________/ johnS 10-3-2012
//
// This defines the base class to a methodology neutral "remote hookin" API
// to the TLM fabric. It defines an API similar to the standard SystemC TLM-2.0
// package however it does so without being "joined at the hip" to a
// mandatory SystemC kernel, and thus allows relatively generic C++
// applications to remotely hook into the fabric.
//
// "Remotely" here refers to the fact that applications hooking into the
// fabric do so from a separately running Linux process that can either
// be on the same machine or a different machine where the SystemC kernel
// that manages the fabric is run. It also refers to "local raw C clients" that
// require a direct SystemC-neutral API to XRTL based TLM sockets.
//
// That SystemC kernel running the fabric by the way can be an OSCI SystemC
// kernel or any mixed language SystemC + SystemVerilog simulator which itself
// may also be connected to an emulator.
//
// The idea then is that this API provides an API to allow remote applicaions
// to remotely hook into such a simulator via either direct linking, or network
// socket connections, or even to more optimized IPCs for the case where the
// application and fabric simulator are on the same host.
//
// To do so it uses strictly TLM-2.0 standard generic payloads that serve
// as a universal container of all transactions bound into and out of the
// TLM fabric simulator.
//
// The semantics of the calls into and out of this API are semantically
// similar to the TLM-2.0 blocking and non-blocking socket transport calls
// ::b_transport(), ::nb_transport_fw(), ::nb_transport_bw(). 
//
// There are 4 types of conduits: supported all of which are derived from
// this base class XlRemoteTlmConduit
//
//   class XlTlmTargetConduit     - TB-side TLM fabric target proxy
//   class XlTlmInitiatorConduit  - TB-side TLM fabric initiator proxy
//   class XlTlmMonitorConduit    - TB-side TLM fabric monitor proxy
//   class XlTlmSubscriberConduit - TB-side TLm fabric subscriber proxy
//
// These 4 classes are all semantically equivalent to their conterparts
// in the SystemC TLM-2.0 world which are, respectively,
//
//   TLM target ports
//   TLM intitator ports
//   Analysis ports (broadcasters)
//   Analysis exports (subscribers)
//
// This conduit class is the base class for XlTlm::XlSyscTlmTargetConduit
// which can be publically accessed from the rest of the SystemC HVL-side
// testbench via its TLM-2.0 target socket. Initiations of all transaction
// operations (write, read transactions) in the HDL-side transactor are
// triggered by generic payload (GP) transactions received over the socket.
//
// Topic: XlTlmConduit set of HVL-side TLM conduit implementation classes.
//
// On the HVL-side conduits are a set of implementation classes
// This conduit class can also be used as an adjunct class for UVM-Connect's
// class uvmc_tlmc2_channel_proxy. By having this conduit embedded in the 
// UVM-Connect library package, all UVM-Connect'ed applications can
// easily gain access to TLM-2 compliant XRTL transactors.
//
// Topic: Support for "raw C" HVL-side testbench models
//
// And finally this conduit can also be directly used in a "raw C" use
// model that is not rooted in a sc_module hierarhcy or an SV-UVM TB,
// but rather "free-form" and potentially threadless C/C++ code.
//
// In this case, only certain SystemC TLM-2.0 classes such as,
// tlm::tlm_generic_payload and tlm::tlm_extension<> are used.
// In this use model, there is no dependency of the sc_module elaboration
// and strict SystemC primitive channel usage. As such, these conduits
// can be used in a non-SystemC, and even non-threaded (i.e. HDL-centric
// "rawC" testbench environments.
//
// Topic: Conformance to TLM-2.0 base protocol
//
// The underlying implementation of this conduit class strictly conforms
// to the rules of the TLM-2.0 base protocol (see chapter 8 of the
// TLM-2.0 2009 LRM). In fact there is considerable error checking
// for compliance to the base protocol so all applications using
// this conduit are expected to follow the base protocol as well.
// Extensions to the base protocol are only minimally supported and in
// any case must be 'ignorable' as per the rules of the TLM-2.0 LRM.
//
// This is to promote maximum interoperability between XLerated TLM
// conduits and other components of an overall TLM fabric.
//
// Special usages of the TLM-2.0 base protocol rules are highlighted here as
// the main use models for XRTL TLM-2.0 compatible target and initiator
// transactors:
//
// The following table is lifted from the Base Protocol Permitted Phase
// Transitions table (BPPPT) found in the TLM-2.0 2009 LRM section 8.2.4:
/*
     Prev     Calling    Phase on     Phase on     Status on  Resp         Next
#    state    path       call         return       return     valid EOL    State
---|--------|----------|------------|------------|-----------|-----|-----|------
1  | //rsp  |  Forward | BEGIN_REQ  |      -     | Accepted  | no  |     | req
---|--------|----------|------------|------------|-----------|-----|-----|------
2  | //rsp  |  Forward | BEGIN_REQ  |   END_REQ  | Updated   | no  |     | //req
---|--------|----------|------------|------------|-----------|-----|-----|------
3  | //rsp  |  Forward | BEGIN_REQ  | BEGIN_RESP | Updated   | yes |     | rsp
---|--------|----------|------------|------------|-----------|-----|-----|------
4  | //rsp  |  Forward | BEGIN_REQ  |      -     | Completed | yes | yes | //rsp
---|--------|----------|------------|------------|-----------|-----|-----|------
5  | req    | Backward |   END_REQ  |      -     | Accepted  | no  |     | //req
---|--------|----------|------------|------------|-----------|-----|-----|------
6  | req    | Backward | BEGIN_RESP |      -     | Accepted  | yes |     | rsp
---|--------|----------|------------|------------|-----------|-----|-----|------
7  | req    | Backward | BEGIN_RESP |   END_RESP | Updated   | yes | yes | //rsp
---|--------|----------|------------|------------|-----------|-----|-----|------
8  | req    | Backward | BEGIN_RESP |      -     | Completed | yes | yes | //rsp
---|--------|----------|------------|------------|-----------|-----|-----|------
9  | //req  | Backward | BEGIN_RESP |      -     | Accepted  | yes |     | rsp
---|--------|----------|------------|------------|-----------|-----|-----|------
10 | //req  | Backward | BEGIN_RESP |   END_RESP | Updated   | yes | yes | //rsp
---|--------|----------|------------|------------|-----------|-----|-----|------
11 | //req  | Backward | BEGIN_RESP |      -     | Completed | yes | yes | //rsp
---|--------|----------|------------|------------|-----------|-----|-----|------
12 | rsp    | Forward  |   END_RESP |      -     | Accepted  | yes | yes | //rsp
---|--------|----------|------------|------------|-----------|-----|-----|------
13 | rsp    | Forward  |   END_RESP |      -     | Completed | yes | yes | //rsp
---|--------|----------|------------|------------|-----------|-----|-----|------
*/
// This table specifies all permitable phase transitions allowed in the TLM-2.0
// base protocol. A few of the usages of the base protocol as applied for
// different transactor types can be found in the XL-VIP open-kit examples
// area for the Wishbone, LVDS, and UART transactors respectively:
//
//   examples/xl_vip/
//
//     XlWishboneTransactorTests/
//       README.wb_xactor.tlm_2_base_protocol_usage
//       README.memory_xactor.tlm_2_base_protocol_usage
//
//     XlLvdsTransactorTests/
//       README.lvds_xactors.tlm_2_base_protocol_usage
//
//     XlUartTransactorTests/
//       README.uart_xactor.tlm_2_base_protocol_usage
//
// Each usage mentions certain line in the BPPPT table above and how they
// are deployed for those particular transactors.
//
// Topic: Temporal decoupling
//
// Snapshot current time for TLM-2.0 timing annotation to be computed
// at the completion of the transaction.
//
//      sc_time initialTimeStamp( sc_core::sc_time_stamp() );
//      sc_time duration;
//
// Socket transport calls are often used to track time advances over
// the life of the transaction.
//
// This mechanism, combined with the TLM-2.0 quantum keeper facility,
// allows testbench models to have localized (intra-thread) control of
// time advances. This avoids the performance penalty of requiring
// frequent time advances in the simulation kernel itself, which
// entails more thread context switching overhead
//
// It is up to modules on the target side of the socket (i.e. those
// implementing the blocking or non-blocking transport calls) in this
// case to properly update the timing annotation in accordance with
// the rules of the TLM-2.0 LRM. For an accelerated bus transactor
// such as the WbMasterTransactor, by definition the execution of the
// transaction itself will consume some non-zero amount of time on the
// HDL-side which actually does advance the simulation kernel time as
// well.
//
// It is important for the driver to accurately annotate the delay
// passed by reference to the socket transport call, to reflect this
// time advance.
//
// The passed in timing annotation delay is always relative to the last
// actual simulation kernel time advance.
//
// if( the passed in delay annotation >= duration of this transaction )
//    Decrement delay annotation by the duration (since the kernel, by
//    definition, has just advanced by this much).
// else
//    Set delay annotation to 0 (since delay is always with respect to
//    last actual time advance).
//
//      duration = sc_core::sc_time_stamp() - initialTimeStamp;
//      if( delay > duration ) delay -= duration;
//      else delay = SC_ZERO_TIME;
//----------------------------------------------------------------------------

class XL_TLM_MS_DECLSPEC XlTlmConduitBase : public XlTransportConduitBase
{
  public:

    //------------------------------------------
    // Conduit <-> Fabric transaction calls

    virtual void bTransport(
        tlm::tlm_generic_payload &/*trans*/ /*, unsigned long long *delay = NULL*/ )
    {   errorUnimplementedSocketFunction(
            "XlTlmConduitBase::bTransport()", __LINE__, __FILE__ ); }

    virtual tlm::tlm_sync_enum nbTransportFw(
        tlm::tlm_generic_payload &/*trans*/,
        tlm::tlm_phase &/*phase*/,
        /*unsigned long long *delay = NULL,*/
        bool isPipelined = false )
    {   printf( "XlTlmConduitBase::nbTransportFw() isPipelined=%d\n",
            isPipelined ); // Just to get rid of the annoying warning.
        errorUnimplementedSocketFunction(
            "XlTlmConduitBase::nbTransportFw()", __LINE__, __FILE__ );
        return tlm::TLM_COMPLETED; }

    virtual tlm::tlm_sync_enum nbTransportBw(
        tlm::tlm_generic_payload &/*trans*/,
        tlm::tlm_phase &/*phase*/,
        /*unsigned long long *delay = NULL,*/
        bool isPipelined = false )
    {   printf( "XlTlmConduitBase::nbTransportBw() isPipelined=%d\n",
            isPipelined ); // Just to get rid of the annoying warning.
        errorUnimplementedSocketFunction(
            "XlTlmConduitBase::nbTransportBw()", __LINE__, __FILE__ );
        return tlm::TLM_COMPLETED; }

    // Note that bTransportStart() and bTransportRet() are only used by rawC
    // clients. In this case initiating a b_transport() is a separate operation
    // from completing one via its return path.
    virtual void bTransportStart(
        tlm::tlm_generic_payload &/*trans*/ )
    {   printf( "XlTlmConduitBase::bTransportStart()\n" );
        errorUnimplementedSocketFunction(
            "XlTlmConduitBase::bTransportStart()", __LINE__, __FILE__ ); }

    virtual void bTransportRet(
        tlm::tlm_generic_payload &/*trans*/ )
    {   printf( "XlTlmConduitBase::bTransportRet()\n" );
        errorUnimplementedSocketFunction(
            "XlTlmConduitBase::bTransportRet()", __LINE__, __FILE__ ); }

    virtual void writeCallin( const tlm::tlm_generic_payload &/*trans*/ )
    {   errorUnimplementedSocketFunction(
            "XlTlmConduitBase::write()", __LINE__, __FILE__ ); }

    virtual void yield()
    {   errorUnimplementedSocketFunction(
            "XlTlmConduitBase::yield()", __LINE__, __FILE__ ); }

    //------------------------------------------------------------------------
    // Constructors/Destructors
    
    XlTlmConduitBase( ConduitKind conduitKind, const char *conduitId=NULL );
    virtual ~XlTlmConduitBase(){}

    virtual void connect( const char *conduitId=NULL );

    //---------------------------------------------------------
    // Accessors                                johnS 10-1-2012
    //---------------------------------------------------------

    bool setIsPipelined( bool enable ) {
        bool old = dIsPipelined; dIsPipelined = enable; return old;  }

    virtual void setEnable( unsigned /*isEnabled*/ )
    {   errorUnimplementedSocketFunction(
            "XlTlmConduitBase::setEnable()", __LINE__, __FILE__ ); }

    virtual void dontBlockOnBTransport()
    {   errorUnimplementedSocketFunction(
            "XlTlmConduitBase::dontBlockOnBTransport()", __LINE__, __FILE__ ); }

    void setPeerConduit( XlTlmConduitBase *peerConduit );
    XlTlmConduitBase *peerConduit() { return dPeerConduit; }

    // Indicate if this is an XL-erlated conduit i/f. Used in UVMC layer
    // to know if connections need to be deferred until start_of_simulation()
    // phase or larter (due to underlying DPI calls.)
    virtual bool isHdlConduitIf() { return false; }

    void inhibitBTransportResponse();

  protected:
    bool dIsPipelined;
    XlTlmConduitBase *dPeerConduit; // Connected conduit.
    tlm::tlm_response_status dCompletionStatus;
    int dIsBTransportInProgress;
    int dInhibitBTransportResponse;

    void setupPeerConduit( const char *conduitId );

  private:
    virtual void dispatchToConduit( void *packet );

  protected:
    //---------------------------------------------------------
    // Error Handlers                             johnS 10-3-12
    //---------------------------------------------------------

    void errorUnimplementedSocketFunction(
        const char *functionName, int line, const char *file ) const;

    void errorNoCallbackProvided(
        const char *functionName, int line, const char *file ) const;
};

} // namespace XlTlm

//----------------------------------------------------------------------------
// XlTlmConduitIfCreate()
//
// This function creates an opaque instance of a class XlTlmConduitIfDriver
// returning just a pointer to its polymorphic base class XlTlmconduitBase
//----------------------------------------------------------------------------

extern "C" XlTlm::XlTlmConduitBase *XlTlmConduitIfCreate();

#endif // _XlTlmConduitBasePkg_h
