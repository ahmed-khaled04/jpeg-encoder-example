//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2026 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef VSI_CAN_TLM_TRANSPORT_ADAPTER_H
#define VSI_CAN_TLM_TRANSPORT_ADAPTER_H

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
#include "VtlTlmCanConfig.h"
#include "tlm.h"

#include "VsiCanTransportAdapter.h"
#include "VsiCanTlmPacketTraits.h"
#include "VsiTlmCommon.h"

class VsiCanTlmTransportAdapter: public VsiCanTransportAdapter
#ifdef VSI_SYSTEM_C_CLIENT
, public sc_module
#endif
{
public:
    using PacketType   = VtlTlmCanConfig;
    using PacketTraits = VsiCanPacketTraits<PacketType>;

#ifdef VSI_SYSTEM_C_CLIENT
    SC_HAS_PROCESS(VsiCanTlmTransportAdapter);

    tlm_utils::simple_initiator_socket<VsiCanTlmTransportAdapter, 32> txFrameSocket;
    tlm_utils::simple_target_socket<VsiCanTlmTransportAdapter, 32> rxFrameSocket;
#else
    RawcTlmApi::RawcTlmInitiatorSocket* txFrameSocket;
    RawcTlmApi::RawcTlmTargetSocket* rxFrameSocket;
#endif

private:
    tlm_generic_payload dTxCanTrans;
    PacketType dTxCanPacket;
    PacketType dRxCanPacket;

    bool dIsFireAndForget;

    void* dCallbackContext;
    VsiCanTransportRxCallbackType dRxCallback;

public:
#ifdef VSI_SYSTEM_C_CLIENT
    VsiCanTlmTransportAdapter(sc_module_name name, const char* txConduitId, const char* rxConduitId);
#else
    VsiCanTlmTransportAdapter(RawcTlmApi::RawcTlmApiThreaded* session, const char* txConduitId, const char* rxConduitId);
#endif
    virtual ~VsiCanTlmTransportAdapter();

    void sendCanPacket() override;
    void registerRxCallback(void* context, VsiCanTransportRxCallbackType callback) override;
    void enableFireAndForget(bool enable) override;
    void setCanId(uint32_t canId, bool isExtendedFrameId) override;
    void setDataLengthInBits(uint16_t dataLengthInBits) override;
    void setCanPayload(uint64_t payload) override;
    uint64_t getTxPayload() const override;
    void transportFw(tlm_generic_payload& trans, tlm_phase& phase);

#ifdef VSI_SYSTEM_C_CLIENT
    void rxFrameBTransport(tlm_generic_payload& trans, sc_time& delay);
    tlm::tlm_sync_enum rxFrameNbTransportFw(tlm_generic_payload& trans, tlm_phase& phase, sc_time& delay);
#endif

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
        VSI_REPORT_FATAL(MSG_VSI_CAN_GATEWAY, messageBuffer);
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
        VSI_REPORT_FATAL(MSG_VSI_CAN_GATEWAY, messageBuffer);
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
        VSI_REPORT_FATAL(MSG_VSI_CAN_GATEWAY, messageBuffer);
    }
};

#endif // VSI_CAN_TLM_TRANSPORT_ADAPTER_H
