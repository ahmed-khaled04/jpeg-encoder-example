//--------------------------------------------------------------------------//
// Siemens EDA                                                              //
// Unpublished work. (C) Copyright 2025 Siemens                             //
//                                                                          //
// This material contains trade secrets or otherwise confidential           //
// information owned by Siemens Industry Software Inc. or its affiliates    //
// (collectively, "SISW"), or its licensors. Access to and use of this      //
// information is strictly limited as set forth in the Customer's           //
// applicable agreements with SISW.                                         //
//--------------------------------------------------------------------------//

#ifndef _VsiGenericPayloadGateway_h
#define _VsiGenericPayloadGateway_h

#include <map>

#ifdef VSI_SYSTEM_C_CLIENT

#include "systemc.h"
#include "simple_target_socket.h"
#include "simple_initiator_socket.h"
#include "XlSyscTlmTimeAdvancer.h"
#else
#define VSI_RAWC_TLM
#include "RawcTlmApi.h"
#include "RawcTlmApiThreaded.h"

namespace RawcTlmApi 
{
    class RawcTlmApiThreaded;
    class RawcTlmInitiatorSocket;
    class RawcTlmTargetSocket;
};
using namespace RawcTlmApi;
#endif

#include "ConvertVpiSimTime.h"
#include "tlm.h"
#include "VsiTlmCommon.h"
#include "XlTlmGenericPayloadConfig.h"
#include <unistd.h>
#include <atomic>

typedef void (*VsiGenericPayloadGatewayRxCallbackType) (tlm_generic_payload& packet, void *context);


class VsiGenericPayloadGateway
#ifdef VSI_SYSTEM_C_CLIENT
: public sc_module 
#endif
{
  public:
#ifdef VSI_SYSTEM_C_CLIENT
    SC_HAS_PROCESS(VsiGenericPayloadGateway);
    tlm_utils::simple_target_socket<VsiGenericPayloadGateway, 32> rxFrameSocket;
    tlm_utils::simple_initiator_socket<VsiGenericPayloadGateway, 32> txFrameSocket;
#else
    RawcTlmApi::RawcTlmInitiatorSocket *txFrameSocket;
    RawcTlmApi::RawcTlmTargetSocket *rxFrameSocket;
    RawcTlmApi::RawcTlmApiThreaded *dSession;
#endif

    private:
        XlTlmGenericPayloadConfig* dTxGenericPacket = nullptr;
        XlTlmGenericPayloadConfig* dRxGenericPacket = nullptr;
        tlm_generic_payload dTxTrans;
        tlm_generic_payload dRxTrans;

        uint8_t *data=nullptr;
        
        bool dIsFireAndForget;

        void *packetCallbackContext;
        VsiGenericPayloadGatewayRxCallbackType packetCallback;

    public:
        VsiGenericPayloadGateway(
    #ifdef VSI_SYSTEM_C_CLIENT
        sc_module_name name,
    #else
        RawcTlmApi::RawcTlmApiThreaded *session,
    #endif
        const char *txConduitId,
        const char *rxConduitId,
        bool dIsFireAndForget=false);
    ~VsiGenericPayloadGateway();

    void enableFireAndForget(bool enable) {dIsFireAndForget = enable;}
    void registerRxCallback(void *context, VsiGenericPayloadGatewayRxCallbackType callback);
    void transportFw(tlm_generic_payload &trans, tlm_phase &phase);

    void setPayload(uint8_t* payload, uint32_t frameLength);
    void setSrcComponentId(uint32_t id);
    void setDestComponentId(uint32_t id);
    void setMemoryAddress(uint32_t address);
    void setMemoryOperation(bool isWrite);
    void setMemoryLearn(bool isLearn);
    uint32_t getSrcComponentId(tlm_generic_payload &trans) const;
    uint32_t getDestComponentId(tlm_generic_payload &trans) const;
    
    void sendPacket();

    private:
    #ifdef VSI_SYSTEM_C_CLIENT 
        void rxFrameBTransport(tlm_generic_payload &trans, sc_time &delay);
        tlm_sync_enum rxFrameNbTransportFw(tlm_generic_payload &trans, tlm_phase &phase, sc_time &delay);   
    #endif

    public:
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
            expectedSyncStatus, actualSyncStatus, line, file);
            VSI_REPORT_FATAL(MSG_VSI_GENERIC_TLM_GATEWAY, messageBuffer);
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
            expectedStatus, actualStatus, line, file);
            VSI_REPORT_FATAL(MSG_VSI_GENERIC_TLM_GATEWAY, messageBuffer);
        }

        void errorOnTransport(
            const char *functionName,
            const char *socketName,
            tlm_phase expectedPhase,
            tlm_phase actualPhase,
            int line, const char *file) const
        {
            char messageBuffer[1024];
            VsiTlmCommon::errorOnTransportPhase(
            messageBuffer, functionName, socketName,
            expectedPhase, actualPhase, line, file);
            VSI_REPORT_FATAL(MSG_VSI_GENERIC_TLM_GATEWAY, messageBuffer);
        }
};
#endif
