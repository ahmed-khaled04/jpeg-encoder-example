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
#ifndef VSI_SIMULATION_CONTROL_COMMAND_EXECUTER_H
#define VSI_SIMULATION_CONTROL_COMMAND_EXECUTER_H

#include "VsiSimCtrlMiscFunctions.h"
#include "VsiSimCtrlInputParser.h"
#include "VsiSimulationBackend.h"

#include <cstring>

#include "systemc.h"
#include "tlm.h"
#include "ConvertVpiSimTime.h"
#include "XlTimeAnalysis.h"

#include "VsiCommon.h"
#include "VSIRoute_Interface.h"

#include "VsiEthTlmMonitor.h"
#include "VsiCanTlmMonitor.h"
#include "VsiCanFdTlmMonitor.h"
#include "VsiLinMonitor.h"
#include "VsiSpiMonitor.h"
#include "VsiPwmMonitor.h"
#include "VsiGenericPayloadMonitor.h"

#include "VsiServerConfigGateway.h"
#include "VsiDatabase.h"

#include "VsiNitWriter.h"

#include <thread>
#include <atomic>
#include <exception>
#include <chrono>
#include <algorithm>
#include <mutex>
#include <condition_variable>
#ifdef DMTCP
#include "dmtcp.h"
#endif

#ifdef _WIN32
    #include <windows.h>
    #include <process.h>
    #include <thread>
#else
    #include <sys/wait.h>
    #include <unistd.h>
    #include <sys/types.h>
#endif


class VsiSimCtrlTlmCmdExec: public sc_module, public VsiSimulationBackend{
    private:
        VSIRoute_Interface* vsiRouteInterface;
        bool dVsiRouteBusEnable;
        bool dIsVsiRouteRunningInAsyncMode;
        VsiEthTlmMonitor *dVsiEthMonitor = NULL;
        VsiCanTlmMonitor *dVsiCanMonitor= NULL;
        VsiCanFdTlmMonitor *dVsiCanFdMonitor= NULL;
        VsiLinMonitor *dVsiLinMonitor= NULL;
        VsiGenericPayloadMonitor *dVsiGenericPayloadMonitor = NULL;
        std::vector <VsiSpiMonitor*> dVsiSpiMonitors;
        std::vector<VsiPwmMonitor*> dVsiPwmMonitor;
        bool isMonitoringInitialized = false;

        VsiServerConfigGateway *dVsiServerConfigGateway;
        uint64_t dNumberOfClients;
        uint64_t dResetIntervalInNs;

        XlTimeAnalysis* dTimeAnalysisVsiRoute;
        std::string returnMessage;

    public:
        VsiSimCtrlTlmCmdExec(
            sc_module_name name,
            uint8_t numberOfClients,
            bool vsiRouteBusEnable,
            VsiServerConfigGateway *vsiServerConfigGateway,
            uint64_t resetInterval);
        ~VsiSimCtrlTlmCmdExec();        

        // Setters
        void setVsiEthMonitor( VsiEthTlmMonitor *dVsiEthMonitor );
        void setVsiCanMonitor( VsiCanTlmMonitor *dVsiCanMonitor );
        void setVsiCanFdMonitor( VsiCanFdTlmMonitor *dVsiCanFdMonitor );
        void setVsiLinMonitor( VsiLinMonitor *dVsiLinMonitor );
        void setVsiSpiMonitor( std::vector <VsiSpiMonitor*> dVsiSpiMonitors );
        void setVsiPwmMonitor( std::vector<VsiPwmMonitor*> dVsiPwmMonitor );
        void setVsiGenericPayloadMonitor( VsiGenericPayloadMonitor *dVsiGenericPayloadMonitor );
        void setVsiRouteInterface(VSIRoute_Interface* vsiRouteInterface);

        uint64_t dStep;
        uint64_t dTotalSimulationTime;
        uint64_t dSyncPeriod;
        uint64_t vsiRouteRemainingTime;
        uint64_t dDataExchangeRate;
        bool watchdogTimeOutExpired;
        unsigned int dVsiRouteInterfacePortNumber;
        std::string dVsiRouteIpAddress;
        SC_HAS_PROCESS(VsiSimCtrlTlmCmdExec);

    private:
        bool printFabricServerClientInfo(std::string clientName);
        void printAllFabricServerClientsInfo();
        void getVsiRouteConnectionStatus();
        uint64_t getVsiRouteRemainderTime();
        bool isFabricServerClient(std::string clientName);
        void displayUsage();
        void readPrefFile( const char* fileName );
        bool stopExecutingCurrentCommand();
        void advanceVsiRoute();
        void runInSteps(uint64_t runTimeInNs);
        void runForever();
        void startNitWriterProcess();
        bool isNitWriterProcessRunning();
        bool isLoggingEnabled();

    public:
        // Command executors
        void execSetSync(VsiSimCtrlParsedCommand parsedCommand);
        void execGetSync(VsiSimCtrlParsedCommand parsedCommand);
        void execSetDataExchangeRate(VsiSimCtrlParsedCommand parsedCommand);
        void execGetDataExchangeRate(VsiSimCtrlParsedCommand parsedCommand);
        void execSetStep(VsiSimCtrlParsedCommand parsedCommand);
        void execGetStep(VsiSimCtrlParsedCommand parsedCommand);
        void execStep(VsiSimCtrlParsedCommand parsedCommand);
        void execRun(VsiSimCtrlParsedCommand parsedCommand);
        void execGetTime();
        void execShow(VsiSimCtrlParsedCommand parsedCommand);
        void execShowFull(VsiSimCtrlParsedCommand parsedCommand);
        void execEnableSnooping(bool enable);
        void execEnableLogging(VsiSimCtrlParsedCommand parsedCommand);
        void execDisableLogging(VsiSimCtrlParsedCommand parsedCommand);
        void enableLoggingComponentSignals(bool enable, std::string componentName);
        void enableLoggingProtocol(bool enable, std::string protocolName);
        void execEnablePeriodicDataExchangeRate(bool enable);
        void execConfig(VsiSimCtrlParsedCommand parsedCommand);
        void execDisplayClientInfo(VsiSimCtrlParsedCommand parsedCommand);
        void execSetSyncRatio(VsiSimCtrlParsedCommand parsedCommand);
        void execGetSyncRatio(VsiSimCtrlParsedCommand parsedCommand);
        void execSetStepRatio(VsiSimCtrlParsedCommand parsedCommand);
        void execGetStepRatio(VsiSimCtrlParsedCommand parsedCommand);
        void execGetVsiRouteConnectionStatus(VsiSimCtrlParsedCommand parsedCommand);
        void execGetVsiRouteParameter(VsiSimCtrlParsedCommand parsedCommand);
        void execSetVpAsyncMode(VsiSimCtrlParsedCommand parsedCommand);
        void execRunVsiRouteAsync(VsiSimCtrlParsedCommand parsedCommand);
        void execHelp();
        void execExit();
        bool executeCommand(VsiSimCtrlParsedCommand parsedCommand) override;
        void advanceVsiRouteBySyncPeriod();
        void runParallel(uint64_t runTimeInNs);
#ifdef DMTCP
        void execCheckpoint(VsiSimCtrlParsedCommand parsedCommand);
#endif
    private:
        void warnLoggingNotEnabledForProtocol(const char* protocolName){
            VSI_INFO(MSG_VSI_SIMCTRL, "%s logging for protocol is not enabled\n", protocolName);
        }
};

#endif // VSI_SIMULATION_CONTROL_COMMAND_EXECUTER_H