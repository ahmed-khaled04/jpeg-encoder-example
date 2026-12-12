//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiVideoToFabricGateway_h
#define _VsiVideoToFabricGateway_h

#ifdef VSI_SYSTEM_C_CLIENT
#include "systemc.h"
#include "simple_target_socket.h"
#include "simple_initiator_socket.h"
#else
#define VSI_RAWC_TLM

#include "RawcTlmApi.h"
#include "RawcTlmApiThreaded.h"
#include "ConvertVpiSimTime.h"
using namespace RawcTlmApi;
namespace RawcTlmApi 
{
    class RawcTlmApiThreaded;
    class RawcTlmInitiatorSocket;
    class RawcTlmTargetSocket;
};
#endif

#include <stdlib.h>
#include "svdpi.h"
#include "tlm.h"
#include "VideoStreamConfig.h"

#include "VsiTlmCommon.h"

//____________________________                                  ______________
// class VsiVideoToFabricGateway \________________________________/ johnS 6-11-21
//----------------------------------------------------------------------------

class VsiVideoToFabricGateway 
#ifdef VSI_SYSTEM_C_CLIENT
: public sc_module 
#endif
{

  public:
#ifdef VSI_SYSTEM_C_CLIENT
    SC_HAS_PROCESS(VsiVideoToFabricGateway);
    tlm_utils::simple_initiator_socket<VsiVideoToFabricGateway, 32> txSocket;
#else
    // TLM sockets for Video interface, to be connected to TLM fabric
    RawcTlmApi::RawcTlmInitiatorSocket *txSocket;
#endif

  private:
    // This object is for sending an initial static configuration on the TLM
    // channel for video streaming.
    XlVip::VideoStreamConfig dConfig;

    // This object is for initiating reusable TX operations (out of the
    // txSocket). Invariant fields are set up apriori at init time for
    // most efficiency.
    tlm_generic_payload dTxTrans;

  public:
    //---------------------------------------------------------
    // Constructors/Destructors

    VsiVideoToFabricGateway(
#ifdef VSI_SYSTEM_C_CLIENT
        sc_module_name name,
#else
        RawcTlmApi::RawcTlmApiThreaded *session,
#endif
        const char *txConduitId,
        unsigned imageWidth, unsigned imageHeight );
    ~VsiVideoToFabricGateway();

  public:
    void configure();

    //---------------------------------------------------------
    // Main packet send/receive functions
    //---------------------------------------------------------

    void sendVideoFrame( unsigned char *payload, unsigned numBytes );

    //---------------------------------------------------------
    // Error Handlers
    //---------------------------------------------------------

    void errorOnTransport(
        const char *functionName,
        const char *socketName,
        tlm_sync_enum expectedSyncStatus,
        tlm_sync_enum actualSyncStatus,
        int line, const char *file) const
    {
        char messageBuffer[1024];
        VsiTlmCommon::errorOnTransportSyncStatus(
            messageBuffer, functionName, socketName,
            expectedSyncStatus, actualSyncStatus, line, file );
        VSI_REPORT_FATAL( MSG_VSI_VIDEO_GATEWAY, messageBuffer );
    }

    void errorOnTransport(
        const char *functionName,
        const char *socketName,
        tlm_response_status expectedStatus,
        tlm_response_status actualStatus,
        int line, const char *file) const
    {
        char messageBuffer[1024];
        VsiTlmCommon::errorOnTransportStatus(
            messageBuffer, functionName, socketName,
            expectedStatus, actualStatus, line, file );
        VSI_REPORT_FATAL( MSG_VSI_VIDEO_GATEWAY, messageBuffer );
    }

    void errorOnTransport(
        const char *functionName,
        const char *socketName,
        tlm_phase expectedPhase,
        tlm_phase actualPhase,
        int line, const char *file ) const
    {
        char messageBuffer[1024];
        VsiTlmCommon::errorOnTransportPhase(
            messageBuffer, functionName, socketName,
            expectedPhase, actualPhase, line, file );
        VSI_REPORT_FATAL( MSG_VSI_VIDEO_GATEWAY, messageBuffer );
    }

};
#endif // _VsiVideoToFabricGateway_h
