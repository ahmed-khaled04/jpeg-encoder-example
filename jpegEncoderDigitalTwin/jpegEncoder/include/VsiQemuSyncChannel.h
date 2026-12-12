//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2026 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiQemuSyncChannel_h
#define _VsiQemuSyncChannel_h



#include <string>
#include <atomic>
#include <cstdint>

//----------------------------------------------------------------------------
// VsiQemuSyncChannel
//
// Dedicated TCP control channel for time-notation synchronisation between
// the VSI FabricServer and a QEMU guest application.
//
// The data plane (UDP Ethernet frames via VsiQemuEthernetBridge) is entirely
// separate and unchanged.  This channel carries only lightweight text
// messages:
//
//   FabricServer -> QEMU:   "SIM_START\n"     (once, at startup)
//   QEMU -> FabricServer:   "READY\n"         (once, at startup)
//   QEMU -> FabricServer:   "SYNC <T>\n"      (guest wants T ns of SC time)
//   FabricServer -> QEMU:   "SYNC_DONE\n"     (T ns of SC time advanced;
//                                              guest may resume)
//   either direction:       "QUIT\n"          (shutdown)
//
// TCP roles:
//   FabricServer = TCP server  (bind, listen, accept)
//   QEMU         = TCP client  (via -chardev socket,...,server=off)
//
// Design constraints:
//   - No SystemC dependency.  Pure POSIX TCP; safe to call from inside an
//     SC_THREAD because the caller (VsiQemuGateway::qemuStepThread) uses
//     the Blocking-IO pattern deliberately: while it is parked in poll()
//     the SC kernel is intentionally frozen between SYNCs.
//   - readLine() uses poll() for byte-stream framing and shutdown
//     detection with a bounded timeout so the SC_THREAD can periodically
//     re-check a termination flag between SYNCs.
//----------------------------------------------------------------------------
class VsiQemuSyncChannel {
public:
    // Result classification returned by readNextMessage().
    enum class SyncMsg {
        SYNC_T,          // "SYNC <T>\n" — outT holds T in ns
        QUIT,           // "QUIT\n" — guest requested shutdown
        DISCONNECTED,   // socket closed / error
        PROTOCOL_ERROR   // any other line — treated as fatal by caller
    };

    // Opens a TCP listen socket on bindAddr:port.
    // Does NOT call accept() yet.
    explicit VsiQemuSyncChannel(const std::string& bindAddr, int port);
    ~VsiQemuSyncChannel();

    // Non-copyable, non-movable
    VsiQemuSyncChannel(const VsiQemuSyncChannel&) = delete;
    VsiQemuSyncChannel& operator=(const VsiQemuSyncChannel&) = delete;

    // Blocks until one QEMU guest connects (accept).
    // Call once after construction, before simulation starts.
    // Returns true on success.
    bool waitForConnection();

    // ---- Startup handshake ----

    // Send "SIM_START\n" to QEMU.  Call after waitForConnection().
    void sendSimStart();

    // Wait for "READY\n" from QEMU.  Returns true on success.
    bool waitForReady();

    // ---- Time-notation loop (SYNC T / SYNC_DONE) ----

    // Poll clientFd for readable data with the given timeout.  The polling
    // loop periodically re-checks `shutdownFlag` so a caller-owned
    // termination request can preempt the wait within `timeoutMs`.
    // Returns:
    //   true  — data is available; caller should call readNextMessage().
    //   false — poll timeout expired (loop and re-check), shutdownFlag
    //           was set, or a socket error occurred (isConnected() will
    //           reflect it).
    bool pollForSyncOrShutdown(int timeoutMs,
                               const std::atomic<bool>& shutdownFlag);

    // Read one line from clientFd and classify it.
    // On SYNC_T, outT is populated with the ns value from "SYNC <T>\n".
    SyncMsg readNextMessage(uint64_t& outT);

    // Send "SYNC_DONE\n" to release the guest for its next iteration.
    void sendSyncDone();

    // Send "QUIT\n" and close the connection.
    void disconnect();

    bool isConnected() const;

    // Returns the raw TCP client socket fd.
    // Used by VsiQemuGateway::runInlineRxLoop to include the sync fd in a
    // two-fd poll() alongside the UDP rx fd. Returns -1 if not connected.
    int getSyncFd() const { return clientFd; }

    // Returns true if readBuffer already contains a complete line (\n).
    // Allows the InlineRx poll loop to skip the poll() syscall and dispatch
    // the sync message immediately without blocking.
    bool hasPendingLine() const
    {
        return readBuffer.find('\n') != std::string::npos;
    }

private:
    int listenFd;
    int clientFd;
    std::atomic<bool> isSyncChannelConnected;
    std::string readBuffer;

    // Read one '\n'-terminated line from clientFd.
    // timeoutMs < 0 = block forever, otherwise poll() timeout in milliseconds.
    // Returns the line (without '\n' / '\r'), or empty on error/timeout.
    std::string readLine(int timeoutMs = -1);
};

#endif // _VsiQemuSyncChannel_h
