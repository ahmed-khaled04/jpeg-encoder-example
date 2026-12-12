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

#ifndef _VsiSpiSlaveGateway_h
#define _VsiSpiSlaveGateway_h

#include <map>
#include <atomic>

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
#include <queue>

#include <pthread.h>

#ifdef VSI_SYSTEM_C_CLIENT
#define YIELD_CONTROL()                XlSyscTlmTimeAdvancer::advanceNs(10);
#define ADVANCE_TIME(timeToAdvance)    XlSyscTlmTimeAdvancer::advanceNs(timeToAdvance);
#else
#define YIELD_CONTROL()                dSession->yield()
#define ADVANCE_TIME(timeToAdvance)    dSession->advanceNs(timeToAdvance)
#endif

typedef void (*VsiSpiSlaveGatewayRxCallbackType) (tlm_generic_payload& spiPacket, void *context);

class VsiSpiSlaveGateway
#ifdef VSI_SYSTEM_C_CLIENT
: public sc_module 
#endif
{
  public:
#ifdef VSI_SYSTEM_C_CLIENT
    SC_HAS_PROCESS(VsiSpiSlaveGateway);
    tlm_utils::simple_target_socket<VsiSpiSlaveGateway, 32> rxFrameSocket;
    tlm_utils::simple_initiator_socket<VsiSpiSlaveGateway, 32> txFrameSocket;
#else
    RawcTlmApi::RawcTlmInitiatorSocket *txFrameSocket;
    RawcTlmApi::RawcTlmTargetSocket *rxFrameSocket;
    RawcTlmApi::RawcTlmApiThreaded *dSession;
#endif

    private:
        tlm_generic_payload dTxSpiTrans;
        tlm_generic_payload dRxSpiTrans;

        pthread_t sendThreadId;
        pthread_t receiveThreadId;

        uint8_t dSpiSlaveSelector;
        bool dIsFireAndForget;

        std::atomic<bool> dSendResponse;
        bool dStopRespondingThread;
        bool dIsInitialized;

        std::queue <tlm_generic_payload *>dFramesQueue;
        pthread_mutex_t dQueueMutex;

        uint8_t* txPayload = nullptr;
        uint8_t* rxPayload = nullptr;

        void *spiPacketCallbackContext;
        VsiSpiSlaveGatewayRxCallbackType spiPacketCallback;

    public:
        VsiSpiSlaveGateway(
    #ifdef VSI_SYSTEM_C_CLIENT
        sc_module_name name,
    #else
        RawcTlmApi::RawcTlmApiThreaded *session,
    #endif
        const char *txConduitId,
        const char *rxConduitId,
        bool dIsFireAndForget=false);
    ~VsiSpiSlaveGateway();
    
    void enableFireAndForget(bool enable) {dIsFireAndForget = enable;}
    void registerRxCallback(void *context, VsiSpiSlaveGatewayRxCallbackType callback);
    void transportFw(tlm_generic_payload &trans);

    void setSpiPayload(uint8_t* payload, uint32_t frameLength);

    void setSpiSlaveSelector(uint8_t slaveSelector);
    uint8_t getSpiSlaveSelector();
    void sendSpiPacket();
    void receiveSpiPacket();
    void enqueueSpiFrame(tlm_generic_payload &trans);
    void initialize();

    static void* sendSpiPacketWrapper(void *context)
    {
        VsiSpiSlaveGateway *me = reinterpret_cast<VsiSpiSlaveGateway *>(context);
        me->sendSpiPacket();
        return NULL;
    }

    static void* receiveSpiPacketWrapper(void *context)
    {
        VsiSpiSlaveGateway *me = reinterpret_cast<VsiSpiSlaveGateway *>(context);
        me->receiveSpiPacket();
        return NULL;
    }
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
            VSI_REPORT_FATAL(MSG_VSI_SPI_SLAVE_GATEWAY, messageBuffer);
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
            VSI_REPORT_FATAL(MSG_VSI_SPI_SLAVE_GATEWAY, messageBuffer);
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
            VSI_REPORT_FATAL(MSG_VSI_SPI_SLAVE_GATEWAY, messageBuffer);
        }
};
#endif
