//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2026 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef VSI_ETH_TLM_TRANSPORT_ADAPTER_H
#define VSI_ETH_TLM_TRANSPORT_ADAPTER_H

#ifdef VSI_SYSTEM_C_CLIENT
#include "systemc.h"
#include "simple_target_socket.h"
#include "simple_initiator_socket.h"
#else
#define VSI_RAWC_TLM
#include "RawcTlmApiThreaded.h"
#endif

#include "tlm.h"
#include "VsiTlmCommon.h"
#include "VsiEthTransportAdapter.h"

class VsiEthTlmTransportAdapter : public VsiEthTransportAdapter
#ifdef VSI_SYSTEM_C_CLIENT
    , public sc_module
#endif
{
public:
#ifdef VSI_SYSTEM_C_CLIENT
    tlm_utils::simple_initiator_socket<VsiEthTlmTransportAdapter, 32> txFrameSocket;
    tlm_utils::simple_target_socket<VsiEthTlmTransportAdapter, 32> rxFrameSocket;
#else
    RawcTlmApi::RawcTlmInitiatorSocket* txFrameSocket;
    RawcTlmApi::RawcTlmTargetSocket* rxFrameSocket;
    RawcTlmApi::RawcTlmApiThreaded* dSession;
#endif

private:
    
    tlm_generic_payload dTxEthTrans;
    
    bool dUseNonBlockingTxForRaw;
    
    void* dCallbackContext;
    VsiEthTransportRxCallbackType dRxCallback;

#ifdef VSI_SYSTEM_C_CLIENT
    sc_event dActivityEvent;
#endif

public:
#ifdef VSI_SYSTEM_C_CLIENT
    VsiEthTlmTransportAdapter(sc_module_name name,
                              const char* txConduitId,
                              const char* rxConduitId,
                              bool isIpGateway);
#else
    VsiEthTlmTransportAdapter(RawcTlmApi::RawcTlmApiThreaded* session,
                              const char* txConduitId,
                              const char* rxConduitId,
                              bool isIpGateway);
#endif
    ~VsiEthTlmTransportAdapter() override;

    void registerRxCallback(void* context, VsiEthTransportRxCallbackType callback) override;
    void setUseNonBlockingTxForRaw(bool useNonBlocking) override;
    
    void sendEtherPacket(XlEtherPacketSnooper::EtherPacket* packet, unsigned packetNumBytes, bool isRawEthernetGateway) override;
    void sendRawEthernetFrame(XlEtherPacketSnooper::EtherPacket* packet, unsigned packetNumBytes, bool isRawEthernetGateway) override;
    
    void yieldControl() override;
    void advanceTimeNs(uint64_t durationNs) override;
    uint64_t getCurrentTimeNs() override;
    void waitForActivity() override;
    void notifyActivity() override;

    // TLM preserves the existing serialized ACK behavior.
    bool canReplyToTcpDataWithoutWaitingForOutstandingAck() const override
    {
        return false;
    }

    // TLM preserves the existing UDP packet-latency behavior.
    bool shouldAdvanceTimeForUdpPacketLatency() const override
    {
        return true;
    }

    // Returns one second for NON_TLM_BASED_ETH builds and zero otherwise.
    uint64_t getTcpClosePropagationDelayNs() const override
    {
#ifdef NON_TLM_BASED_ETH
        return 1000000000;
#else
        return 0;
#endif
    }
    void transportFw(tlm_generic_payload& trans);

private:
    void sendEthernetFrame(XlEtherPacketSnooper::EtherPacket* packet, unsigned packetNumBytes, bool isRawEthernetGateway);

public:
#ifdef VSI_SYSTEM_C_CLIENT
    void rxFrameBTransport(tlm_generic_payload& trans, sc_time& delay);
    tlm::tlm_sync_enum rxFrameNbTransportFw(tlm_generic_payload& trans, tlm_phase& phase, sc_time& delay);
#else
    static void rxFrameBTransport(tlm_generic_payload& trans, void* context);
    static tlm_sync_enum rxFrameNbTransportFw(tlm_generic_payload& trans, tlm_phase& phase, void* context);
#endif

    void errorOnTransportSyncStatus(const char* functionName,
                                    const char* socketName,
                                    tlm_sync_enum expectedStatus,
                                    tlm_sync_enum actualStatus,
                                    int line,
                                    const char* file) const;
    void errorOnTransportStatus(const char* functionName,
                                const char* socketName,
                                tlm_response_status expectedStatus,
                                tlm_response_status actualStatus,
                                int line,
                                const char* file) const;
    void errorOnTransportPhase(const char* functionName,
                               const char* socketName,
                               tlm_phase expectedPhase,
                               tlm_phase actualPhase,
                               int line,
                               const char* file) const;
};

#endif // VSI_ETH_TLM_TRANSPORT_ADAPTER_H
