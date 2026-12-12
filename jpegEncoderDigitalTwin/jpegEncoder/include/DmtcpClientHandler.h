//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2026 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//
//
// SIMPLIFIED IMPLEMENTATION: No monitor thread. All checkpoint protocol
// handling is done directly in DMTCP event hooks to avoid race conditions.
//
//----------------------------------------------------------------------------//
#ifndef DMTCP_CLIENT_HANDLER_H
#define DMTCP_CLIENT_HANDLER_H

#include <atomic>
#include <cstdint>
#include <functional>
#include <string>

#include "VsiCommon.h"
#include "DmtcpHelperFunctions.h"

// ---------------------------------------------------------------------------
// Class: DmtcpClientHandler
//
// A simplified client-side DMTCP plugin that coordinates checkpoint/restart
// with the FabricServer's DmtcpCheckpointCoordinator.
//
// KEY DESIGN: No monitor thread. All checkpoint protocol I/O happens directly
// in the DMTCP event hooks. This eliminates race conditions where a monitor
// thread could be frozen by DMTCP while holding data.
//
// Checkpoint Protocol:
// 1. Server sends "CHECKPOINT_INCOMING"
// 2. Client (in preCheckpoint) reads it, sends "CHECKPOINT_READY"
// 3. DMTCP saves checkpoint image
// 4. After resume/restart, server sends "CHECKPOINT_DONE"
// ---------------------------------------------------------------------------

class DmtcpClientHandler {
public:
    DmtcpClientHandler();
    ~DmtcpClientHandler();

    // Callback types
    using ReconnectCallback = std::function<void()>;
    using PauseCallback = std::function<void()>;
    using ResumeCallback = std::function<void()>;
    using GetTimeNsCallback = std::function<uint64_t()>;

    // Set callbacks for checkpoint coordination
    void setReconnectCallback(ReconnectCallback callback);
    void setPauseCallback(PauseCallback callback);
    void setResumeCallback(ResumeCallback callback);
    void setGetTimeNsCallback(GetTimeNsCallback callback);

    // Initialize DMTCP plugin - connects to checkpoint server
    bool initializePlugin();

    // Query checkpoint state
    bool isCheckpointInProgress() const;

    // Get singleton instance (for static DMTCP callbacks)
    static DmtcpClientHandler* getInstance();

    // DMTCP event handler - called by the plugin system
    void handleDmtcpEvent(int event, void* data);

private:
    // DMTCP event handlers
    void preCheckpoint();
    void postCheckpoint();
    void postRestart();

    // Client connection (handles all socket operations)
    //DmtcpClientConnect m_clientConnect;

    // Checkpoint state
    std::atomic<bool> m_checkpointInProgress;

    // Callbacks
    ReconnectCallback m_reconnectCallback;
    PauseCallback m_pauseCallback;
    ResumeCallback m_resumeCallback;
    GetTimeNsCallback m_getTimeNsCallback;

    // Singleton instance
    static DmtcpClientHandler* s_instance;
};

#endif // DMTCP_CLIENT_HANDLER_H
