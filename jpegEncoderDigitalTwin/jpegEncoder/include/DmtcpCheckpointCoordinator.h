//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2026 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//
#ifndef DMTCP_CHECKPOINT_COORDINATOR_H
#define DMTCP_CHECKPOINT_COORDINATOR_H

#include <atomic>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <pthread.h>
#include <string>

#include "VsiCommon.h"
#include "DmtcpHelperFunctions.h"

// ---------------------------------------------------------------------------
// Class: DmtcpCheckpointCoordinator
// 
// A server-side DMTCP plugin class that coordinates checkpoints across a
// FabricServer and multiple simulation clients. Uses a messaging protocol
// over dedicated checkpoint coordination sockets.
//
// This class coordinates checkpoint lifecycle callbacks triggered by DMTCP
// and is used by the simulation control code to synchronize checkpoint,
// resume, and restart behavior.
//
// Usage:
//   1. Create DmtcpCheckpointCoordinator instance in FabricServer
//   2. Call initializePlugin() to register DMTCP plugin hooks
//   3. Set the reconnect/advance-time callbacks needed by the runtime
// ---------------------------------------------------------------------------

class DmtcpCheckpointCoordinator {
public:
    // -----------------------------------------------------------------------
    // Callback type for reconnection logic (called after restart)
    // 
    // This callback is invoked from a separate thread AFTER DMTCP's thread
    // restoration is complete, avoiding pthread_create failures during restart.
    // -----------------------------------------------------------------------
    using ReconnectCallback = std::function<void()>;

    // -----------------------------------------------------------------------
    // Callback type for advancing simulation time (called before checkpoint)
    //
    // This callback is invoked during preCheckpoint to advance SystemC time
    // to a synchronization point before taking the checkpoint. This ensures
    // all simulation threads reach a consistent state.
    // -----------------------------------------------------------------------
    using AdvanceNsCallback = std::function<void(uint64_t ns)>;

    // -----------------------------------------------------------------------
    // Constructor: Initialize the checkpoint coordinator
    // -----------------------------------------------------------------------
    explicit DmtcpCheckpointCoordinator();
    
    // -----------------------------------------------------------------------
    // Destructor: Clean up resources and stop all threads
    // -----------------------------------------------------------------------
    ~DmtcpCheckpointCoordinator();

    // -----------------------------------------------------------------------
    // Initialize DMTCP plugin and start reconnect monitor thread
    //
    // Must be called early, before any sockets are created. The actual
    // plugin registration happens via DMTCP_DECL_PLUGIN macro, but this
    // method starts the reconnect monitor thread.
    // -----------------------------------------------------------------------
    void initializePlugin();

    // -----------------------------------------------------------------------
    // Set callback for reconnection after restart
    //
    // @param callback Function to call after DMTCP restart completes
    // -----------------------------------------------------------------------
    void setReconnectCallback(ReconnectCallback callback);

    // -----------------------------------------------------------------------
    // Set callback for advancing simulation time before checkpoint
    //
    // @param callback Function to call to advance time (e.g., advanceNs)
    // -----------------------------------------------------------------------
    void setAdvanceNsCallback(AdvanceNsCallback callback);

    // -----------------------------------------------------------------------
    // Set callback for reading the current simulation time in nanoseconds
    //
    // Used in postCheckpoint to embed the simulation time in the checkpoint
    // directory name (e.g., convert.timeInNs()).
    // -----------------------------------------------------------------------
    using GetTimeNsCallback = std::function<uint64_t()>;
    void setGetTimeNsCallback(GetTimeNsCallback cb);

    // -----------------------------------------------------------------------
    // Set the checkpoint name for the current checkpoint
    //
    // @param checkpointName The checkpoint name to associate with the checkpoint
    // -----------------------------------------------------------------------
    void setCheckpointName(const std::string& checkpointName);

    // -----------------------------------------------------------------------
    // Query whether a checkpoint is currently in progress
    // -----------------------------------------------------------------------
    bool isCheckpointInProgress() const;

    // -----------------------------------------------------------------------
    // Get the singleton instance (for use in static DMTCP callbacks)
    // -----------------------------------------------------------------------
    static DmtcpCheckpointCoordinator* getInstance();

    // -----------------------------------------------------------------------
    // DMTCP event handler - called by the DMTCP plugin system
    //
    // Handles PRECHECKPOINT, RESUME, and RESTART events.
    // -----------------------------------------------------------------------
    void handleDmtcpEvent(int event, void* data);

    // -----------------------------------------------------------------------
    // DMTCP API wrappers:
    // - isDmtcpEnabled() calls dmtcp_enable()
    // - initiateCheckpoint() calls dmtcp_checkpoint()
    // -----------------------------------------------------------------------
    bool isDmtcpEnabled();
    int initiateCheckpoint();

private:
    // -----------------------------------------------------------------------
    // DMTCP event hook implementations
    // -----------------------------------------------------------------------
    void preCheckpoint();   ///< Called before checkpoint is taken
    void postCheckpoint();  ///< Called after checkpoint (resume path)
    void postRestart();     ///< Called after restart from checkpoint image

    // -----------------------------------------------------------------------
    // Reconnect monitor thread function
    //
    // Waits for signal from postRestart and executes the reconnect callback.
    // This ensures the callback runs AFTER DMTCP's thread restoration is
    // complete, avoiding pthread_create failures.
    // -----------------------------------------------------------------------
    static void* reconnectMonitorThread(void* arg);

    // Checkpoint coordination state
    std::atomic<bool> m_checkpointInProgress;
    std::mutex m_checkpointMutex;

    // Reconnection callback
    ReconnectCallback m_reconnectCallback;

    // Advance time callback (called before checkpoint)
    AdvanceNsCallback m_advanceNsCallback;

    // Get current simulation time callback (used to name checkpoint dirs)
    GetTimeNsCallback m_getTimeNsCallback;

    // Deferred reconnect mechanism
    // Avoids calling sc_spawn during DMTCP's postRestart by deferring
    // the reconnect callback to a pre-existing thread
    pthread_t m_reconnectThread;
    std::mutex m_reconnectMutex;
    std::condition_variable m_reconnectCond;
    std::atomic<bool> m_reconnectNeeded;
    std::atomic<bool> m_reconnectThreadRunning;

    std::string m_checkpointName;

    // Singleton instance for static DMTCP callbacks
    static DmtcpCheckpointCoordinator* s_instance;
};

#endif // DMTCP_CHECKPOINT_COORDINATOR_H
