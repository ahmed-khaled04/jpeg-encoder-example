//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2025 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiPwmGateway_h
#define _VsiPwmGateway_h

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

#include "tlm.h"
#include "VsiTlmCommon.h"
#include <unistd.h>

#define MSG_VSI_PWM_GATEWAY   "VSI-PWM-GATEWAY"
#define DUTY_CYCLE_MAX_VALUE  100
#define DUTY_CYCLE_MIN_VALUE  0

typedef void (*VsiPwmGatewayRxCallbackType) (uint8_t dutyCycle, uint64_t period, void *context);
struct VsiPwmParameters
{
    uint64_t period;
    uint8_t dutyCycle;
};

class VsiPwmGateway
#ifdef VSI_SYSTEM_C_CLIENT
: public sc_module
#endif
{
    public:
    #ifdef VSI_SYSTEM_C_CLIENT
        SC_HAS_PROCESS(VsiPwmGateway);
        tlm_utils::simple_initiator_socket<VsiPwmGateway, 32> txFrameSocket;
        tlm_utils::simple_target_socket<VsiPwmGateway, 32> rxFrameSocket;
        #else
        RawcTlmApi::RawcTlmInitiatorSocket *txFrameSocket;
        RawcTlmApi::RawcTlmTargetSocket *rxFrameSocket;
    #endif
    private:
        // This object is for reusable TX operations
        tlm_generic_payload dTxPwmTrans;
        
        bool dIsFireAndForget;
        
        void *pwmPacketCallbackContext;
        VsiPwmGatewayRxCallbackType pwmPacketCallback;

    public:

        //---------------------------------------------------------
        // Constructors/Destructors
        //---------------------------------------------------------
        VsiPwmGateway(
    #ifdef VSI_SYSTEM_C_CLIENT
        sc_module_name name,
    #else
        RawcTlmApi::RawcTlmApiThreaded *session,
    #endif
        const char *txConduitId,
        const char *rxConduitId);
        ~VsiPwmGateway();

        VsiPwmParameters pwmParameters;

        void enableFireAndForget(bool enable) {dIsFireAndForget = enable;}

        //---------------------------------------------------------
        // Main methods used for callbacks and send operations
        //--------------------------------------------------------- 
        void registerRxCallback(void *context, VsiPwmGatewayRxCallbackType callback);
        void transportFw(tlm_generic_payload &trans, tlm_phase &phase);
        void sendPwmPacket();

        //---------------------------------------------------------
        // Setters and getters for PWM parameters
        //--------------------------------------------------------- 
        void setPwmPeriod(uint64_t period);
        void setPwmDutyCycle(uint8_t dutyCycle);
        uint64_t getPwmPeriod();
        uint8_t getPwmDutyCycle();

    private:
    #ifdef VSI_SYSTEM_C_CLIENT 
        void rxFrameBTransport(tlm_generic_payload &trans, sc_time &delay);
        tlm_sync_enum rxFrameNbTransportFw(tlm_generic_payload &trans, tlm_phase &phase, sc_time &delay);   
    #endif

    public:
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
            expectedSyncStatus, actualSyncStatus, line, file);
            VSI_REPORT_FATAL(MSG_VSI_PWM_GATEWAY, messageBuffer);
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
            VSI_REPORT_FATAL(MSG_VSI_PWM_GATEWAY, messageBuffer);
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
            VSI_REPORT_FATAL(MSG_VSI_PWM_GATEWAY, messageBuffer);
        }
};
#endif // _VsiPwmGateway_h

