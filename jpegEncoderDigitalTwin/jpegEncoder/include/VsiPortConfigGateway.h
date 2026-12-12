//---------------------------------------------------------------------------//
// Unpublished work. Copyright 2023 Siemens                                  //
//                                                                           //
// This material contains trade secrets or otherwise confidential            //
// information owned by Siemens Industry Software Inc. or its affiliates     //
// (collectively, "SISW"), or its licensors. Access to and use of this       //
// information is strictly limited as set forth in the Customer's applicable //
// agreements with SISW.                                                     //
//---------------------------------------------------------------------------//


#ifndef _VsiPortConfigGateway_h
#define _VsiPortConfigGateway_h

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
#include "VsiConfig.h"
#include "VsiTlmCommon.h"

// ---------------------------------------------------------------------------
// Class VsiPortConfigGateway
// ---------------------------------------------------------------------------
class VsiPortConfigGateway
#ifdef VSI_SYSTEM_C_CLIENT
: public sc_module 
#endif
{
  public:
#ifdef VSI_SYSTEM_C_CLIENT
    SC_HAS_PROCESS(VsiPortConfigGateway);

    tlm_utils::simple_initiator_socket<VsiPortConfigGateway, 32> txFrameSocket;
    tlm_utils::simple_target_socket<VsiPortConfigGateway, 32> rxFrameSocket;
#else

    RawcTlmApi::RawcTlmApiThreaded * dSession;

    RawcTlmApi::RawcTlmInitiatorSocket *txFrameSocket;
    RawcTlmApi::RawcTlmTargetSocket *rxFrameSocket;
#endif
  private:
    tlm_generic_payload dTxTrans;
    // declare the reusable struct
    ExchangedConfiguration  exchangedConfigStruct;
    bool configurationDone;
  public:
    //---------------------------------------------------------
    // Constructor/destructor
    //---------------------------------------------------------
    VsiPortConfigGateway( 
#ifdef VSI_SYSTEM_C_CLIENT
      sc_module_name name,
#else
      RawcTlmApiThreaded *session,
#endif
      const char *txConduitId,
      const char *rxConduitId);
    ~VsiPortConfigGateway();
            
  private:

#ifdef VSI_SYSTEM_C_CLIENT
    void rxFrameBTransport(tlm_generic_payload &trans, sc_time &delay );
    tlm_sync_enum rxFrameNbTransportFw(tlm_generic_payload &trans, tlm_phase &phase, sc_time &delay );   
#endif
    void sendOnConfigPort(unsigned char * toBeSent);
	
  public:
    void transportFw(tlm_generic_payload &trans, tlm_phase &phase);
    uint64_t getSimulationStep();
    uint64_t getTotalSimulationTime();
    double getClientStepRatio();
    bool isStopRequested();
    void sendCustomDataTypeSize(const char customDataTypeName[CUSTOM_DATA_TYPE_MAX_SIZE], uint64_t sizeInBytes);
    void sendTerminatePacket();
    bool isConfigurationDone();
    
    // Declare a variable that will hold value for all the variables that can be configured
    uint64_t simulationStepInNs;
    uint64_t totalSimulationTimeInNs;
    bool stopRequested;
    double clientStepRatio;
  
  private:
    //---------------------------------------------------------
    // Errors
    //---------------------------------------------------------
    void errorOnTransport(const char *functionName,
        int line, const char *file)
    {   char messageBuffer[1024];
        sprintf(messageBuffer, "%s: Error on transport socket [line #%d of '%s'].\n",
            functionName, line, file);
        VSI_REPORT_FATAL( MSG_VSI_PORT_CONFIG, messageBuffer);
    }

    void errorOnTransportPhase(const char *functionName, tlm_phase expectedPhase, tlm_phase actualPhase,
        int line, const char *file)
    {   
        char messageBuffer[1024];
        VsiTlmCommon::errorOnTransportPhase(
            messageBuffer, functionName, "rxFrameSocket",
            expectedPhase, actualPhase, line, file );
        VSI_REPORT_FATAL( MSG_VSI_PORT_CONFIG, messageBuffer );
    }
 
};
#endif //_VsiPortConfigGateway_h