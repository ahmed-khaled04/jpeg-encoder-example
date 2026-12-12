//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2026 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//
#ifndef VSI_SILKIT_EXECUTION_STATE_H
#define VSI_SILKIT_EXECUTION_STATE_H

#include <condition_variable>
#include <cstdint>
#include <mutex>

class VsiSilKitExecutionState
{
public:
    // Stores the shared state used by the command thread and the SilKit
    // time-sync callback. Access is protected so both threads see consistent
    // values while a run or step is in progress.
    VsiSilKitExecutionState(uint64_t defaultStepNs, uint64_t totalSimulationTimeNs);

    // Updates and reads the current virtual simulation time.
    void setCurrentTimeNs(uint64_t nowNs);
    uint64_t currentTimeNs() const;

    // Starts a run for a duration or for a requested number of controller
    // steps. Both operations calculate a target time and mark the operation
    // as active.
    void runFor(uint64_t durationNs);
    void step(uint32_t numberOfSteps);

    // Changes the state used by the time-sync callback when a target is
    // reached or when the controller is shutting down.
    void pause();
    void requestExit();
    bool isExitRequested() const;

    // Wakes threads waiting on one of the condition-variable predicates.
    void notify();
    void waitUntilStepFinished();
    void waitUntilResumedOrExit();

    // Accesses and updates the default step size and configured stop times.
    uint64_t defaultStepNs() const;
    void setDefaultStepNs(uint64_t value);
    uint64_t targetStopTimeNs() const;
    uint64_t totalSimulationTimeNs() const;

private:
    // Protects all state below, which is shared by the command and callback
    // threads.
    mutable std::mutex dMutex;
    std::condition_variable dCondition;

    // Current time, requested stop time, and optional overall simulation end.
    uint64_t dCurrentTimeNs;
    uint64_t dTargetStopTimeNs;
    uint64_t dTotalSimulationTimeNs;
    uint64_t dDefaultStepNs;

    // Flags used by the condition-variable wait predicates.
    bool dIsPaused;
    bool dStepInProgress;
    bool dExitRequested;
};

#endif // VSI_SILKIT_EXECUTION_STATE_H
