//============================================================================
// @(#) $Id: XlTlmConduitPkg.h 2013 2022-05-08 06:17:20Z jstickle $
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

#ifndef _XlTlmConduitPkg_h
#define _XlTlmConduitPkg_h

#include <stdio.h>
#include <vector>
#include "svdpi.h"

#include "XlTlmConduitBasePkg.h"

#ifdef XL_TLM_REMOTE_CLIENT
#include "XlRemoteTlmConduitPkg.h"
#endif // XL_TLM_REMOTE_CLIENT

using std::vector;

//----------------------------------------------------------------------------
// The XlTlmConduitPkg implements the following TLM fabric classes:
//
// class XlTlmConduitIfDriver - HDL-side TLM fabric interface
//
// class XlTlmTargetConduit - TB-side TLM fabric target proxy
// class XlTlmInitiatorConduit - TB-side TLM fabric initiator proxy
// class XlTlmMonitorConduit - TB-side TLM fabric monitor proxy
// class XlTlmSubscriberConduit - TB-side TLm fabric subscriber proxy
//----------------------------------------------------------------------------

// The classes defined in this package are part of the XlVip namespace
// which is a namespace for XL-VIP open-kit classes that use the SystemC
// TLM-2.0 methodology.

namespace XlTlm {

//__________________________                                  ________________
// class XlTlmTargetConduit \________________________________/ johnS 10-1-2012
//
// class XlTlmTargetConduit is a TLM-2.0 compatible proxy socket for
// XRTL or remote targets. Semantically it is very similar to the
// simple_initiator_socket convenience socket of the TLM-2.0 standard.
// In fact the methods this class provides were intentionally given
// identical names to their counterparts in class simple_initiator_socket:
//
//   ::registerNbTransportBw() - Backward path callback registration
//   ::bTransport()              - Forward path blocking transport
//   ::nbTransportFw()          - Forward path non-blocking transport
//
// There may be a bit of confusion as to why this is called a "target" conduit
// vs. its TLM-2.0 counterpart which is called a simple "initiator" socket.
//
// The reason is that the conduit is a "proxy" representing an actual target
// at the opposite endpoint somewhere else in the fabric (XRTL or remote)
// that it is itself the real target. It thus represents a "stub" that you
// could connect to a local initiator rather than itself being an initiator.
//
// Whereas a simple_initiator_socket is a convenience object you can place into
// a module intended to actually be an initiator.
//----------------------------------------------------------------------------

template < typename MYTYPE >
class XlTlmTargetConduit : public XlTlmConduitBase {

  private:
    typedef tlm::tlm_sync_enum (MYTYPE::*NbTransportBwCallbackType)(
        tlm::tlm_generic_payload &trans, tlm::tlm_phase &phase
        /*, unsigned long long *delay*/ );
    typedef void (MYTYPE::*BTransportRetCallbackType)(
        tlm::tlm_generic_payload &trans );

    MYTYPE *dNbTransportContext;
    NbTransportBwCallbackType dNbTransportBwCallback;

    MYTYPE *dBTransportRetContext;
    BTransportRetCallbackType dBTransportRetCallback;

  public:
    //---------------------------------------------------------
    // Constructors/Destructors
    //---------------------------------------------------------

    XlTlmTargetConduit( const char *conduitId = NULL )
      : XlTlmConduitBase( CONDUIT_IS_A_TARGET, conduitId ),
        dNbTransportContext(NULL), dNbTransportBwCallback(NULL),
        dBTransportRetContext(NULL), dBTransportRetCallback(NULL)
    {   setupPeerConduit( conduitId ); }

    ~XlTlmTargetConduit() { }

    //---------------------------------------------------------
    // ::registerNbTransportBw()                johnS 10-1-2012
    // ::registerBTransportRet()
    //
    // Register backward path callback method of application class.
    // Register btransport return path callback method of application class.
    //---------------------------------------------------------

    void registerNbTransportBw( MYTYPE *transportContext,
        NbTransportBwCallbackType nbTransportBwCallback )
    {   dNbTransportContext = transportContext;
        dNbTransportBwCallback = nbTransportBwCallback; }

    void registerBTransportRet( MYTYPE *transportContext,
        BTransportRetCallbackType bTransportRetCallback )
    {   dBTransportRetContext = transportContext;
        dBTransportRetCallback = bTransportRetCallback; }

    //--------------------------------------------------------------------
    // Remote -> Fabric callins
    //--------------------------------------------------------------------

    //---------------------------------------------------------
    // ::bTransport()
    // ::nbTransportFw()
    //---------------------------------------------------------

    virtual void bTransport(
        tlm::tlm_generic_payload &trans /*, unsigned long long *delay = NULL*/ )
    {   dPeerConduit->bTransport( trans /*, delay*/ ); }

    virtual tlm::tlm_sync_enum nbTransportFw(
        tlm::tlm_generic_payload &trans, tlm::tlm_phase &phase,
        /*unsigned long long *delay = NULL,*/
        bool isPipelined = false )
    {   return dPeerConduit->nbTransportFw(
        trans, phase, /*delay,*/ isPipelined ); }

    //---------------------------------------------------------
    // ::bTransportStart()
    //
    // Note that bTransportStart() and bTransportRet() functions are
    // only used by rawC clients. In this case initiating a b_transport() is a
    // separate operation from completing one via its return path.
    //---------------------------------------------------------

    virtual void bTransportStart(
        tlm::tlm_generic_payload &trans /*, unsigned long long *delay = NULL*/ )
    {   dPeerConduit->bTransportStart( trans /*, delay*/ ); }

    //---------------------------------------------------------
    // ::yield()
    //---------------------------------------------------------

    virtual void yield() { dPeerConduit->yield(); }

    //--------------------------------------------------------------------
    // Fabric -> Remote callbacks
    //--------------------------------------------------------------------

    //---------------------------------------------------------
    // ::nbTransportBw()
    //
    // Non-blocking transport callback for backward path calls.
    //---------------------------------------------------------

    virtual tlm::tlm_sync_enum nbTransportBw(
        tlm::tlm_generic_payload &trans, tlm::tlm_phase &phase,
        /*unsigned long long *delay = NULL,*/
        bool isPipelined = false )
    {
        if( dNbTransportBwCallback )
            return (dNbTransportContext->*dNbTransportBwCallback)(
                trans, phase /*, delay*/ );
        else errorNoCallbackProvided(
            "XlTlmTargetConduit::nbTransportBw()", __LINE__, __FILE__ );

        return tlm::TLM_COMPLETED;
    }

    //---------------------------------------------------------
    // ::bTransportRet()
    //
    // Blocking transport return path callback.
    // See note above about bTransportStart() and bTransportRet() functions.
    //---------------------------------------------------------

    virtual void bTransportRet( tlm::tlm_generic_payload &trans ) {
#ifdef XL_TLM_REMOTE_CLIENT
        // This signals to to peer conduit XlRemoteTlmConduit to release
        // anything waiting on bTransportInProgress status.
        XlRemoteTlmConduit *conduit
            = static_cast<XlRemoteTlmConduit *>(dPeerConduit);
        conduit->checkForBTransportInProgress(trans);

        if( dBTransportRetCallback )
            return (dBTransportRetContext->*dBTransportRetCallback)( trans );
#endif // XL_TLM_REMOTE_CLIENT
    }

    //---------------------------------------------------------
    // Accessors                                johnS 10-1-2012
    //---------------------------------------------------------

    virtual bool isHdlConduitIf() { return dPeerConduit->isHdlConduitIf(); }
};

//_____________________________                               ________________
// class XlTlmInitiatorConduit \_____________________________/ johnS 10-1-2012
//
// class XlTlmInitiatorConduit is a TLM-2.0 compatible proxy socket for
// XRTL or remote targets.  Semantically it is very similar to the
// simple_target_socket convenience socket of the TLM-2.0 standard.
// In fact the methods this class provides were intentionally given
// identical names to their counterparts in class simple_target_socket:
//
//   ::registerBTransport()     - Forward path blocking transport callback
//                                registration
//   ::registerNbTransportFw()  - Forward path non-blocking transport
//                                callback registration
//   ::nbTransportBw()          - Backward path non-blocking transport
//
// There may be a bit of confusion as to why this is called an "initiator"
// conduit vs. its TLM-2.0 counterpart which is called a simple "target" socket.
//
// The reason is that the conduit is a "proxy" representing an actual initiator
// at the opposite endpoint somewhere else in the fabric (XRTL or remote)
// that it is itself the real initiator. It thus represents a "stub" that you
// could connect to a local target rather than itself being an target.
//
// Whereas a simple_target_socket is a convenience object you can place into
// a module intended to actually be a target.
//----------------------------------------------------------------------------

template < typename MYTYPE >
class XlTlmInitiatorConduit : public XlTlmConduitBase {

  private:
    typedef void (MYTYPE::*BTransportCallbackType)(
        tlm::tlm_generic_payload &trans /*, unsigned long long *delay*/ );
    typedef tlm::tlm_sync_enum (MYTYPE::*NbTransportFwCallbackType)(
        tlm::tlm_generic_payload &trans, tlm::tlm_phase &phase
        /*, unsigned long long *delay*/ );

    MYTYPE *dBTransportContext;
    MYTYPE *dNbTransportContext;
    BTransportCallbackType dBTransportCallback;
    NbTransportFwCallbackType dNbTransportFwCallback;

  public:
    //---------------------------------------------------------
    // Constructors/Destructors
    //---------------------------------------------------------

    XlTlmInitiatorConduit( const char *conduitId = NULL )
      : XlTlmConduitBase( CONDUIT_IS_AN_INITIATOR, conduitId ),
        dBTransportContext(NULL), dNbTransportContext(NULL),
        dBTransportCallback(NULL), dNbTransportFwCallback(NULL)
    {   setupPeerConduit( conduitId ); }

    ~XlTlmInitiatorConduit() { }

    //---------------------------------------------------------
    // ::registerBTransport()                  johnS 1-3-2013
    // ::registerNbTransportFw()
    //
    // Register forward path callbacks of application class.
    //---------------------------------------------------------

    void registerBTransport( MYTYPE *transportContext,
            BTransportCallbackType bTransportCallback ) {
        dBTransportContext = transportContext;
        dBTransportCallback = bTransportCallback; }

    void registerNbTransportFw( MYTYPE *transportContext,
            NbTransportFwCallbackType nbTransportFwCallback ) {
        dNbTransportContext = transportContext;
        dNbTransportFwCallback = nbTransportFwCallback; }

    //--------------------------------------------------------------------
    // Remote -> Fabric callins
    //--------------------------------------------------------------------

    //---------------------------------------------------------
    // ::nbTransportBw()
    //---------------------------------------------------------

    virtual tlm::tlm_sync_enum nbTransportBw(
        tlm::tlm_generic_payload &trans, tlm::tlm_phase &phase,
        /*unsigned long long *delay = NULL, */
        bool isPipelined=false )
    {   return dPeerConduit->nbTransportBw(
            trans, phase, /*delay,*/ isPipelined ); }

    //--------------------------------------------------------------------
    // Fabric -> Remote callbacks
    //--------------------------------------------------------------------

    //---------------------------------------------------------
    // ::bTransport()
    // ::nbTransportFw()
    //
    // Blocking, non-blocking transport callback for forward path calls.
    //---------------------------------------------------------

    virtual void bTransport(
        tlm::tlm_generic_payload &trans /*, unsigned long long *delay = NULL*/ ) {

        if( dBTransportCallback == NULL ) {
            errorNoCallbackProvided(
                "XlTlmInitiatorConduit::bTransportCallback()",
                    __LINE__, __FILE__ );
            return;
        }
        // Perform application blocking op itself.
        (dBTransportContext->*dBTransportCallback)( trans /*, delay*/ );
    }

    virtual tlm::tlm_sync_enum nbTransportFw(
        tlm::tlm_generic_payload &trans, tlm::tlm_phase &phase,
        /*unsigned long long *delay = NULL,*/
        bool isPipelined = false )
    {
        if( dNbTransportFwCallback == NULL )
            errorNoCallbackProvided(
                "XlTlmInitiatorConduit::nbTransportFw()", __LINE__, __FILE__ );
        else return (dNbTransportContext->*dNbTransportFwCallback)(
            trans, phase /*, delay*/ );
        return tlm::TLM_COMPLETED;
    }

    //---------------------------------------------------------
    // Accessors                                johnS 10-1-2012
    //---------------------------------------------------------

    virtual bool isHdlConduitIf() { return dPeerConduit->isHdlConduitIf(); }
};

//___________________________                                 ________________
// class XlTlmMonitorConduit \_______________________________/ johnS 10-1-2012
//
// class XlTlmMonitorConduit is a TLM-2.0 compatible proxy socket for
// XRTL or remote broadcasters.
//
// This conduit is a "proxy" representing an actual broadcaster analysis port
// (such as you would typically find in monitors) at the opposite endpoint
// somewhere else in the fabric (XRTL or remote) that it is itself the real
// broadcaster. It thus represents a "stub" that you could connect to a local
// subscriber(s) rather than itself being a subcriber.
//
// You can also think of this as a canonical TLM monitor conduit API. This is
// a generic, protocol neutral conduit designed to carry monitor records
// captured in a protocol specific HDL-side monitor transactor through a
// TLM-2.0 compliant analysis port, and on to be broadcasted to all subscribers
// to that analysis port.
//
// The entire transport conduit from the HDL-side transactor to the
// analysis port subscribers is protocol-neutral and can be used for really
// any type of monitor. Only the HDL-side transactor and the final
// destination subscribers have protocol specfic knowledge of how to form
// and interpret the monitor records respectively.
//----------------------------------------------------------------------------

template <typename MYTYPE>
class XlTlmMonitorConduit : public XlTlmConduitBase {

  private:
    typedef void (MYTYPE::*WriteCallbackType)(
        const tlm::tlm_generic_payload &trans );

    MYTYPE *dWriteContext;
    WriteCallbackType dWriteCallback;

  public:
    //---------------------------------------------------------
    // Constructors/Destructors
    //---------------------------------------------------------

    XlTlmMonitorConduit( const char *conduitId = NULL )
      : XlTlmConduitBase( CONDUIT_IS_A_MONITOR, conduitId )
    {   setupPeerConduit( conduitId ); }

    ~XlTlmMonitorConduit() { }

    //---------------------------------------------------------
    // ::registerWriteCallback()                johnS 10-1-2012
    //
    // Register write callback method of application class.
    //---------------------------------------------------------

    void registerWriteCallback( MYTYPE *writeContext,
            WriteCallbackType writeCallback ) {
        dWriteContext = writeContext; dWriteCallback = writeCallback; }

    //---------------------------------------------------------
    // Accessors                                johnS 10-1-2012
    //---------------------------------------------------------

    virtual void setEnable( unsigned isEnabled ) {
        dPeerConduit->setEnable( isEnabled ); }

    virtual bool isHdlConduitIf() { return dPeerConduit->isHdlConduitIf(); }

    //--------------------------------------------------------------------
    // Fabric -> Remote callbacks
    //--------------------------------------------------------------------

    //---------------------------------------------------------
    // ::nbTransportFw()
    //
    // Non-blocking transport callback for forward path calls.
    // Here, the nbTransportFw() is overloaded for use
    // with monitor broadcast callbacks to propagate monitored
    // GP transactions to TLM subscribers.
    //---------------------------------------------------------
    
    virtual tlm::tlm_sync_enum nbTransportFw(
        tlm::tlm_generic_payload &trans, tlm::tlm_phase &/*phase*/,
        /*unsigned long long *delay = NULL,*/
        bool isPipelined = false )
    {   if( dWriteCallback == NULL )
            errorNoCallbackProvided(
                "XlTlmMonitorConduit::nbTransportFw()", __LINE__, __FILE__ );
        else (dWriteContext->*dWriteCallback)( trans );
        return tlm::TLM_COMPLETED;
    }
};

//______________________________                              ________________
// class XlTlmSubscriberConduit \____________________________/ johnS 8-13-2012
//
// class XlTlmSubscriberConduit is a TLM-2.0 compatible proxy socket for
// XRTL or remote subscribers.
//
// This conduit is a "proxy" representing an actual subscriber analysis export
// at the opposite endpoint somewhere else in the fabric (XRTL or remote) that
// it is itself the real subcriber. It thus represents a "stub" that you could
// connect to a local broadcaster's analysis port rather than itself being a
// broadcaster.
//----------------------------------------------------------------------------

class XlTlmSubscriberConduit : public XlTlmConduitBase {

  public:
    //---------------------------------------------------------
    // Constructors/Destructors
    //---------------------------------------------------------

    XlTlmSubscriberConduit( const char *conduitId = NULL )
      : XlTlmConduitBase( CONDUIT_IS_A_SUBSCRIBER, conduitId )
    {   setupPeerConduit( conduitId ); }

    ~XlTlmSubscriberConduit() { }

    //--------------------------------------------------------------------
    // Remote -> Fabric callins
    //--------------------------------------------------------------------

    //---------------------------------------------------------
    // ::writeCallin()
    // ::write()       - Alternate name for TLM-2.0 compatability
    //---------------------------------------------------------

    virtual void writeCallin( const tlm::tlm_generic_payload &trans ) {
        dPeerConduit->writeCallin( trans ); }

    virtual void write( const tlm::tlm_generic_payload &trans ) {
        dPeerConduit->writeCallin( trans ); }
};

} // namespace XlTlm

#endif // _XlTlmConduitPkg_h
