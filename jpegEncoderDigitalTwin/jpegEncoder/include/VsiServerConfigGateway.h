//--------------------------------------------------------------------------//
// Siemens EDA                                                              //
// Unpublished work. (C) Copyright 2023 Siemens                             //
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
#ifndef _VsiServerConfigGateway_h_
#define _VsiServerConfigGateway_h_


#include "systemc.h"
#include "tlm.h"
#include "ConvertVpiSimTime.h"

#include "VsiTimeSync.h"

#include "simple_target_socket.h"
#include "simple_initiator_socket.h"

#include "VsiConfig.h"
#include "VsiTlmCommon.h"
#include "VsiDatabase.h"

typedef void (*VsiServerConfigGatewayRxCallbackType)(
    ExchangedConfiguration* exchangedConfiguration, void *context );

class VsiServerConfigGateway{
  private:
    uint8_t dNumberOfVsiPorts;
    tlm::tlm_generic_payload dTxTrans;
    ExchangedConfiguration  exchangedConfig;
    VsiServerConfigGatewayRxCallbackType dRecvPacket;
    void * dRecvContext;
    bool stopRequested;
    uint64_t dCachedSimulationStepInNs;
    uint64_t dCachedTotalSimulationTimeInNs;
  
  public:
    //---------------------------------------------------------
    // Constructor/destructor
    //---------------------------------------------------------
    VsiServerConfigGateway(uint8_t numberOfVsiPorts);
    ~VsiServerConfigGateway() { }

  private:
    tlm::tlm_sync_enum rxFrameNbTransportFw(
      int portId,
      tlm::tlm_generic_payload &trans,
      tlm::tlm_phase &phase, sc_time &delay);
    void rxFrameBTransport(
      int portId,
      tlm::tlm_generic_payload &trans, 
      sc_time &delay);
    void transportFw(tlm::tlm_generic_payload &trans, tlm::tlm_phase &phase, int portId);

  public:
    void sendInitialVariables(uint64_t simulationStepInNs, uint64_t totalSimulationTimeInNs); 
    void sendOnConfigPort(uint64_t dataToSend, uint8_t command, int portIdToExclude = -1);
    void sendOnConfigPortById(double dataToSend, uint8_t command, int portId);
    void sendOnConfigPortById(uint64_t dataToSend, uint8_t command, int portId);
    void resendInitialVariablesById(int portId);
    std::vector< tlm_utils::simple_target_socket_tagged<VsiServerConfigGateway, 32> * >
    rxConfigPorts;
    std::vector< tlm_utils::simple_initiator_socket<VsiServerConfigGateway, 32> * >
    txConfigPorts;

    void registerRxCallback( void *context, VsiServerConfigGatewayRxCallbackType callback ){
        dRecvContext = context;
        dRecvPacket = callback;
    }
    bool isStopRequested();
    void setStopRequested(bool stopReq);
    void sendConfigurationDone();
 
  private:
    //---------------------------------------------------------
    // Errors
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
        VSI_SC_FATAL( MSG_VSI_SERVER_CONFIG, messageBuffer );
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
        VSI_SC_FATAL( MSG_VSI_SERVER_CONFIG, messageBuffer );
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
        VSI_SC_FATAL( MSG_VSI_SERVER_CONFIG, messageBuffer );
    }
    
    void errorUnexpectedRxPacket( const char *functionName ){   
        char messageBuffer[1024];
        sprintf( messageBuffer,
            "%s: Received an unexpected RX packet at a time when the "
            "'expected RX packet' queue was empty.\n",
            functionName );
        VSI_SC_FATAL( MSG_VSI_SERVER_CONFIG, messageBuffer );
    }

};
#endif //_VsiServerConfigGateway_h_
