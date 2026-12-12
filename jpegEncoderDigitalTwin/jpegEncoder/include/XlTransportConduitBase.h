//============================================================================
// @(#) $Id: XlTransportConduitBase.h 2001 2021-12-10 23:05:04Z jstickle $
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

#ifndef _XlTransportConduitBase_h
#define _XlTransportConduitBase_h

#include <string>
#include <map>

namespace XlTlm {

//______________________________                              ________________
// class XlTransportConduitBase \____________________________/ johnS 4-27-2018
//----------------------------------------------------------------------------

class XlTransportConduitBase {
  public:
    typedef enum {
        CONDUIT_KIND_IS_UNSPECIFIED = 0,
        CONDUIT_IS_A_TARGET = 1,
        CONDUIT_IS_AN_INITIATOR = 2,
        CONDUIT_IS_A_MONITOR = 3,
        CONDUIT_IS_A_SUBSCRIBER = 4,
        CONDUIT_IS_FMI = 5
    } ConduitKind;

  private:
    ConduitKind dConduitKind;
    std::string dConduitId;
    unsigned long long dRemoteConduitHandle;
    unsigned dClientIndex; // Index used map to mutli-client socket connections.

  public:
    XlTransportConduitBase( const char *conduitId );

    //---------------------------------------------------------
    // ::findConduitObject()
    // ::dispatchToConduit()
    //---------------------------------------------------------

    static XlTransportConduitBase *findConduitObject( const char *conduitId );
    static void registerConduitObject(
        const char *conduitId, XlTransportConduitBase *conduit );

    virtual void dispatchToConduit( void *packet ) = 0;

    //------------------------------------------------------------------------
    // Accessors
    //------------------------------------------------------------------------

    void setRemoteConduitHandle( unsigned long long remoteConduitHandle ){
        dRemoteConduitHandle = remoteConduitHandle; }
    unsigned long long remoteConduitHandle() const {
        return dRemoteConduitHandle; }

    void setClientIndex( unsigned clientIndex ){ dClientIndex = clientIndex; }
    unsigned clientIndex() const { return dClientIndex; }

    const char *id() const { return dConduitId.c_str(); }
    void setId( const char *conduitId ) {
        dConduitId = (conduitId==NULL ? "" : conduitId); }

    void setConduitKind( ConduitKind conduitKind ){
        dConduitKind = conduitKind; }
    ConduitKind conduitKind() const { return dConduitKind; }
};

} // namespace XlTlm

#endif // _XlTransportConduitBase_h
