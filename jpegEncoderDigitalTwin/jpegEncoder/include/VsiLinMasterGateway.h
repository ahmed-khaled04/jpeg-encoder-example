//--------------------------------------------------------------------------//
// Siemens EDA                                                              //
// Unpublished work. (C) Copyright 2024 Siemens                             //
//                                                                          //
// This material contains trade secrets or otherwise confidential           //
// information owned by Siemens Industry Software Inc. or its affiliates    //
// (collectively, "SISW"), or its licensors. Access to and use of this      //
// information is strictly limited as set forth in the Customer's           //
// applicable agreements with SISW.                                         //
//--------------------------------------------------------------------------//

#ifndef _VsiLinMasterGateway_h
#define _VsiLinMasterGateway_h



#ifdef VSI_SYSTEM_C_CLIENT
#include "systemc.h"
#include "simple_target_socket.h"
#include "simple_initiator_socket.h"
#include "XlSyscTlmTimeAdvancer.h"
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

#include "VsiLinSlaveGateway.h"
#include "tlm.h"
#include "VsiTlmCommon.h"

#include "XlLinMasterFrame.h"
#include <unistd.h>

#include "VtlTlmLinCommon.h"
#include "VtlTlmLinMasterConfig.h"
#include "VtlTlmLinSlaveConfig.h"

#define CHECKSUM_SIZE 1

class VsiLinMasterGateway 
#ifdef VSI_SYSTEM_C_CLIENT
:  public sc_module 
#endif
{
  public:
#ifdef VSI_SYSTEM_C_CLIENT   
    SC_HAS_PROCESS( VsiLinMasterGateway );
    tlm_utils::simple_target_socket<VsiLinMasterGateway, 32> rxFrameSocket;
    tlm_utils::simple_initiator_socket<VsiLinMasterGateway, 32> txFrameSocket;
#else
    RawcTlmApi::RawcTlmInitiatorSocket *txFrameSocket;
    RawcTlmApi::RawcTlmTargetSocket *rxFrameSocket;
    RawcTlmApi::RawcTlmApiThreaded *dSession;
#endif
    VsiLinSlaveGateway *dSlaveNode;
  private:
    // We use deque here to be able to use pop_front() method
    // which is efficient O(1) compared to using vector and
    // shifting all elements in the vector after removing first
    // element which is efficient O(N).
    std::deque <XlLinMasterFrame*> dScheduleTable;

    // Since we will popping / pushing elements from the front of the dScheduleTable
    // The following queue will be used to preserve the frames that are sent. as these
    // will be sent in the next step
    std::deque <XlLinMasterFrame*> dNextScheduleTable;
    std::map <uint8_t, std::deque <XlLinMasterFrame*>> dScheduleTableForEtf;
    // Create two pointers to which queue will be used for sending frames
    // and which one will be populated while using the other one
    std::deque <XlLinMasterFrame*>* sendQueue;
    std::deque <XlLinMasterFrame*>* populateQueue;

    // pointer to the frame that is expected to be received
    XlLinMasterFrame* expectedFrame;
    // Vector of ETF frame clientIds that have been received
    uint8_t dNumOfReceivedEtfResponses;
    bool isChecksumCorrupted;
    bool haveSlaveJob;

    VtlTlmLinMasterConfig *dLinConfig;

#ifdef VSI_SYSTEM_C_CLIENT
    sc_event dStartDispatching;
#else
    bool dStartDispatching;
#endif
    bool dIsFireAndForget;
    void sendEtfFrame( tlm_generic_payload &trans, XlLinMasterFrame* frame );
    void sendUcfFrame( tlm_generic_payload &trans, XlLinMasterFrame* frame );


  public:
    VsiLinMasterGateway( 
#ifdef VSI_SYSTEM_C_CLIENT
        sc_module_name name,
#else
        RawcTlmApiThreaded *session,
#endif
        const char* txConduitId,
        const char* rxConduitId,
        bool haveSlaveJob,
        const char* slaveTxConduitId = NULL,
        const char* slaveRxConduitId = NULL,
        bool dIsFireAndForget = false
    );
    ~VsiLinMasterGateway();

#ifdef VSI_SYSTEM_C_CLIENT
    void start_of_simulation() {}
#endif

    void addFrameId( uint8_t frameId, XlLinFrameType frameType, uint64_t frameTime );
    void addAssociatedFrameIdForEtfFrame( uint8_t etfFrameId, uint8_t associatedFrameId, uint64_t frameTime );
    void start();
    void transportFw(tlm_generic_payload &trans, tlm_phase &phase);
    void addFrameIdForSlaveJob( int8_t frameId, bool isPublisher, uint8_t dataLength, void (*callback)(XlLinSlaveFrame*, void* context), void *context, int associatedFrameId = DEFAULT_ASSOCIATED_ID );
    void updateDataForSlaveJob( uint8_t frameId, uint8_t *data, bool isSend );
    template<typename T> void setLinPayloadBitsForSlaveJob(T& dataToSet, uint16_t startBit, uint16_t bitSize, uint8_t frameId){
        dSlaveNode -> setLinPayloadBits( dataToSet, startBit, bitSize, frameId );
    }
    template<typename T> void readLinPayloadBitsForSlaveJob(T &dataToRead, uint16_t startBit, uint16_t bitSize, uint8_t frameId, uint16_t arraySize = 1){
        dSlaveNode -> readLinPayloadBits( dataToRead, startBit, bitSize, frameId, arraySize );
    }
    void setLinPayloadBitsForStringArrayForSlaveJob(std::string *stringArray, uint16_t arraySize, uint16_t startBit, uint16_t bitSize, uint8_t frameId){
        dSlaveNode -> setLinPayloadBitsForStringArray( stringArray, arraySize, startBit, bitSize, frameId );
    }
    void readLinPayloadBitsForStringArrayForSlaveJob(std::string *stringArray, uint16_t arraySize, uint16_t startBit, uint16_t bitSize, uint8_t frameId){
        dSlaveNode -> readLinPayloadBitsForStringArray( stringArray, arraySize, startBit, bitSize, frameId );
    }
#ifdef VSI_SYSTEM_C_CLIENT
    void rxFrameBTransport(
        tlm_generic_payload &trans, sc_time &delay );

    tlm::tlm_sync_enum rxFrameNbTransportFw(
        tlm_generic_payload &trans,
        tlm::tlm_phase &phase, sc_time &delay );
#endif
    
  
  private:
    void dispatchScheduleTable();

    void sendMasterRequest( XlLinMasterFrame* frame );

    void handleEtfFrameConflict(uint8_t etfFrameId);
  public:
    void warningSendingEtfRequest( uint8_t id )
    {
        VSI_WARN( MSG_VSI_LIN_MASTER_GATEWAY,
            "Master node failed to receive response for event triggered "
            "frame ID '%d', sending unconditional frames according to "
            "schedule table associated with the event triggered frame ID.\n",
            id );
    }

    void errorSendingRequest(
        uint8_t id, const char *functionName, int line, const char *file)
    {  
        VSI_ERROR(MSG_VSI_LIN_MASTER_GATEWAY, "Error in function '%s', "
            "Master node failed to receive response for frame ID '%d' "
            "[line #%d of '%s'].\n", functionName, id, line, file);
    }

    void errorWrongFrameId(
        uint8_t expectedId, uint8_t actualId,
        const char *functionName, int line, const char *file)
    {
        VSI_ERROR(MSG_VSI_LIN_MASTER_GATEWAY, "Error in function '%s', "
            "Master node received response with frame ID '%d' while waiting "
            " for response of frame ID '%d' "
            "[line #%d of '%s'].\n", functionName, actualId, expectedId, line, file);
    }

    void WarnWrongChecksum(
        uint8_t id, uint8_t checksum,
        const char *functionName, int line, const char *file)
    {
        VSI_WARN(MSG_VSI_LIN_MASTER_GATEWAY, "In function '%s', "
            "Master node received response with frame ID %d[x%x] with wrong "
            "checksum 'x%x' [line #%d of '%s'].\n",
            functionName, id, id, checksum, line, file);
    }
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
            VSI_REPORT_FATAL( MSG_VSI_LIN_MASTER_GATEWAY, messageBuffer );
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
            VSI_REPORT_FATAL( MSG_VSI_LIN_MASTER_GATEWAY, messageBuffer );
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
            VSI_REPORT_FATAL( MSG_VSI_LIN_MASTER_GATEWAY, messageBuffer );
        }
};

#endif // _VsiLinMasterGateway_h
