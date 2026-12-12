//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiVideoFromFabricGateway_h
#define _VsiVideoFromFabricGateway_h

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

#include "svdpi.h"
#include "tlm.h"
#include "VideoStreamConfig.h"

#include "VsiTlmCommon.h"

typedef void (*VsiVideoFromFabricGatewayRxCallbackType)(
    unsigned char *payload, unsigned numBytes, void *context );

//_________________________________                             ______________
// class VsiVideoFromFabricGateway \___________________________/ johnS 6-11-21
//----------------------------------------------------------------------------

class VsiVideoFromFabricGateway 
#ifdef VSI_SYSTEM_C_CLIENT
: public sc_module 
#endif
{

  public:
    // TLM sockets for Ethernet interface, to be connected to TLM Ethernet switch
#ifdef VSI_SYSTEM_C_CLIENT
    SC_HAS_PROCESS(VsiVideoFromFabricGateway);
    tlm_utils::simple_target_socket<VsiVideoFromFabricGateway, 32> rxSocket;
    tlm_utils::simple_initiator_socket<VsiVideoFromFabricGateway, 32> configSocket;
#else
    RawcTlmApi::RawcTlmTargetSocket *rxSocket;
    RawcTlmApi::RawcTlmInitiatorSocket *configSocket;
#endif
    // This object is for receiving an initial static configuration on the TLM
    // channel for video streaming.
    XlVip::VideoStreamConfig dConfig;

  private:
    VsiVideoFromFabricGatewayRxCallbackType dRecvVideoFrame;
    void *dRecvVideoFrameContext;

  public:
    //---------------------------------------------------------
    // Constructors/Destructors

    VsiVideoFromFabricGateway(
#ifdef VSI_SYSTEM_C_CLIENT
        sc_module_name name,
#else
        RawcTlmApi::RawcTlmApiThreaded *session,
#endif
        const char *rxConduitId,
        const char *txConduitId,
        unsigned imageWidth, unsigned imageHeight );
    ~VsiVideoFromFabricGateway();

    // -------------------------------------------------------------
    // Topic: TLM-2.0 target required transport virtual functions
    // -------------------------------------------------------------
    //
    // | ::nb_transport_***()
    //
    // This is the TLM-2.0 compliant ~transport~ function required to be
    // registered with TLM-2.0 target socket, ~rxEtherSocket~.
    //
    // It is the callback which processes RX frames being broadcast to the
    // TLM bus.
    //---------------------------------------------------------

    // (begin inline source)
    tlm_sync_enum nb_transport_fw_rx_video(
        tlm_generic_payload &trans, tlm_phase &phase );
    
#ifdef VSI_SYSTEM_C_CLIENT
  private:
    tlm_sync_enum rxFrameNbTransportFw(
        tlm_generic_payload &trans,
        tlm_phase &phase, sc_time &delay );
#endif
    // (end inline source)

  public:
    void registerRxCallback( void *context, VsiVideoFromFabricGatewayRxCallbackType callback ){
        dRecvVideoFrameContext = context;
        dRecvVideoFrame = callback;
    }
    void configure();

    //---------------------------------------------------------
    // Accessors
    //---------------------------------------------------------
    unsigned getImageWidth() { return dConfig.getImageWidth(); }
    unsigned getImageHeight() { return dConfig.getImageHeight(); }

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

    void errorStaticConfigsOnly( const char *functionName,
        int line, const char *file ) const
    {   
        char messageBuffer[1024];
        sprintf( messageBuffer,
            "Error in %s: Only static configuration ops (config, query) are "
            "allowed on the ::nb_transport_fw() calls of the 'configSocket' "
            "port of the VIDEO slave driver [line #%d of '%s'].\n",
            functionName, line, file );
        VSI_REPORT_FATAL( MSG_VSI_VIDEO_GATEWAY, messageBuffer );
    }

    void errorUnexpectedRxPacket( const char *functionName )
    {   char messageBuffer[1024];
        sprintf( messageBuffer,
            "%s: Received an unexpected RX packet at a time when the "
            "'expected RX packet' queue was empty.",
            functionName );
        VSI_REPORT_FATAL( MSG_VSI_VIDEO_GATEWAY, messageBuffer );
    }
};
#endif // _VsiVideoFromFabricGateway_h
