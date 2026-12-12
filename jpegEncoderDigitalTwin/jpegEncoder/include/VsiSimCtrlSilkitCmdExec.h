//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2026 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//
#ifndef VSI_SILKIT_CMD_EXEC_H
#define VSI_SILKIT_CMD_EXEC_H

#include "VsiCanMonitor.h"
#include "VsiCanFdMonitor.h"
#include "VsiEthMonitor.h"
#include "VsiSilKitExecutionState.h"
#include "VsiSilkitSession.h"
#include "VsiSimCtrlInputParser.h"
#include "VsiSimulationBackend.h"

#include <chrono>
#include <cstdint>

class VsiSimCtrlSilkitCmdExec : public VsiSimulationBackend
{
public:
    VsiSimCtrlSilkitCmdExec(VsiSilKitSession& session,
                            VsiCanMonitor& canMonitor,
                            VsiCanFdMonitor& canFdMonitor,
                            VsiEthMonitor& ethernetMonitor,
                            uint64_t simStepNs,
                            uint64_t totalSimulationTimeNs,
                            bool hasSynchronizedParticipants);
    ~VsiSimCtrlSilkitCmdExec() override;

    bool executeCommand(VsiSimCtrlParsedCommand parsedCmd) override;
    void onSimulationStep(std::chrono::nanoseconds now, std::chrono::nanoseconds duration);

    uint64_t getCurrentTimeNs() const;
    uint64_t defaultStepNs() const;
    bool isExitRequested() const;
    bool hasSynchronizedParticipants() const;

    void runFor(uint64_t durationNs);
    void runToTotalSimTime();
    void step(uint32_t numSteps);
    void stopSimulation(const char* reason);

private:

    VsiSilKitSession& dSession;
    VsiSilKitExecutionState dExecutionState;
    VsiCanMonitor& dCanMonitor;
    VsiCanFdMonitor& dCanFdMonitor;
    VsiEthMonitor& dEthernetMonitor;
    bool dHasSynchronizedParticipants;

    void enableSnooping(bool enable);
    void enableLogging(bool enable, const VsiSimCtrlParsedCommand& command);
    void showDatabase(bool full, const VsiSimCtrlParsedCommand& command);
    bool isLoggingEnabled() const;
    bool isNitWriterProcessRunning();
    bool startNitWriterProcess();
    void stopNitWriterProcess(bool forceStop = false);
};

#endif // VSI_SILKIT_CMD_EXEC_H