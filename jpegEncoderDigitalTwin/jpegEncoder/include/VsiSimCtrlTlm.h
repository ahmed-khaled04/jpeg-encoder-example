//--------------------------------------------------------------------------//
// Siemens EDA                                                              //
// Unpublished work. (C) Copyright 2021 Siemens                             //
//                                                                          //
// This material contains trade secrets or otherwise confidential           //
// information owned by Siemens Industry Software Inc. or its affiliates    //
// (collectively, "SISW"), or its licensors. Access to and use of this      //
// information is strictly limited as set forth in the Customer's           //
// applicable agreements with SISW.                                         //
//--------------------------------------------------------------------------//
    
#ifndef _VsiSimCtrl_h_
#define _VsiSimCtrl_h_


#ifdef _WIN32
#include <windows.h>
#include <process.h>
#else
#include <fcntl.h>
#include <sys/stat.h>
#include <pthread.h>
#include <spawn.h>
#endif

#include <string>
#include <functional>
#include <utility>

#include "systemc.h"
#include "tlm.h"
#include "ConvertVpiSimTime.h"
#include "XlTimeAnalysis.h"

#include "VsiTimeSync.h"
#include "VsiFontCustomize.h"

#include "VsiSimCtrlTlmCmdExec.h"
#include "VsiSimCtrlInputParser.h"


class VsiSimCtrlTlm : public sc_module {

  private:
    uint8_t dNumberOfClients;
    bool dVsiRouteBusEnable;

    VsiEthTlmMonitor *dVsiEthMonitor = NULL;
    VsiCanTlmMonitor *dVsiCanMonitor = NULL;
    VsiCanFdTlmMonitor *dVsiCanFdMonitor = NULL;
    VsiLinMonitor *dVsiLinMonitor = NULL;
    VsiGenericPayloadMonitor *dVsiGenericPayloadMonitor = NULL;
    std::vector <VsiSpiMonitor*> dVsiSpiMonitors;
    std::vector<VsiPwmMonitor*> dVsiPwmMonitor;
    bool isMonitoringInitialized = false;

    bool isVsiSimInputParserLaunched;
    
    VsiSimCtrlParsedCommand parsedCommand;

    VSIRoute_Interface* vsiRouteInterface;
    unsigned int dVsiRouteInterfacePortNumber;
    std::string dVsiRouteIpAddress;
    
    bool watchdogTimeOutExpired;
    VsiSimCtrlTlmCmdExec* dVsiSimuCtrlCmdExec;
    VsiSimCtrlInputParser* dVsiSimCtrlInputParser;
    static VsiDatabase *dVsiDatabase;

    XlTimeAnalysis* dTimeAnalysis;

  // Optional hook for an external protocol owner that must be released
  // when simulation control exits or the watchdog expires.
    std::function<void()> externalTerminationHandler;


  public:
    //---------------------------------------------------------
    // Constructor/destructor
    //---------------------------------------------------------
    VsiSimCtrlTlm(
        sc_module_name name,
        uint8_t numberOfClients,
        bool vsiRouteBusEnable,
        std::string commandFilePath,
        uint64_t resetIntervalInNs,
        std::string fileName);
    ~VsiSimCtrlTlm();
    SC_HAS_PROCESS(VsiSimCtrlTlm);
    
  private:
    void printDatabase( std::string &sPortName, std::string &sSigName, bool full);
  public:
    bool simCtrlMainThread();
    void waitUntilAllCustomDataTypesSizesAreSent();
    void handleReceivedPacket(ExchangedConfiguration* exchangedConfig);
    void initializeVsiRouteInterface();
    void initializeEthSignalsMonitor(VsiEthTlmMonitor *vsiSignalsEthMonitor);
    void initializeCanSignalsMonitor(VsiCanTlmMonitor *vsiSignalsCanMonitor);
    void initializeCanFdSignalsMonitor(VsiCanFdTlmMonitor *vsiSignalsCanFdMonitor);
    void initializeLinSignalsMonitor(VsiLinMonitor *vsiSignalsLinMonitor);
    void initializeSpiSignalsMonitor(std::vector <VsiSpiMonitor*> vsiSignalsSpiMonitors);
    void initializePwmSignalsMonitor(std::vector<VsiPwmMonitor*> vsiSignalsPwmMonitor);
    void initializeGenericPayloadSignalsMonitor(VsiGenericPayloadMonitor *vsiSignalsGenericMonitor);



    VsiServerConfigGateway* vsiServerConfigGateway;

    void setExternalTerminationHandler(std::function<void()> handler) {
        externalTerminationHandler = std::move(handler);
    }

  private:
    void notifyExternalTermination() {
        if (externalTerminationHandler) {
            externalTerminationHandler();
        }
    }

    
    void watchdogThread(){
        const unsigned long long WATCHDOG_TIMEOUT
            = dVsiSimuCtrlCmdExec -> dTotalSimulationTime;
        XlSyscTimeAdvancer::advanceNs( WATCHDOG_TIMEOUT );
        VSI_DEBUG( MSG_VSI_SIMCTRL,
            "The total simulation time has ended @ %llu ns, stopping the simulation now.\n", 
            convert.timeInNs());
        
        watchdogTimeOutExpired = true;
        dVsiSimuCtrlCmdExec -> watchdogTimeOutExpired = true;

      notifyExternalTermination();
    }
};

#endif //_VsiSimCtrl_h_
