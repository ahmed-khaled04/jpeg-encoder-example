//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2026 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiQemuEthernetBridge_h
#define _VsiQemuEthernetBridge_h

// We are using linux sendto/recvfrom APIs in this component, so we exclude Windows builds entirely
// until a Windows-compatible implementation is added

#ifdef VSI_SYSTEM_C_CLIENT
#include <systemc.h>
#endif

#include "VsiEthernetGateway.h"
#include "VsiCommon.h"
#ifdef VSI_SYSTEM_C_CLIENT
#include "async_event.h"
#endif

#include "XlEtherPacketSnooper.h"
#include <netinet/in.h>
#include <string>
#include <thread>
#include <mutex>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <vector>
#include <queue>

#ifndef NON_TLM_BASED_ETH
#ifndef VSI_SYSTEM_C_CLIENT
namespace RawcTlmApi { class RawcTlmApiThreaded; }
#endif
#endif

#define DEFAULT_HOST_ADDRESS "127.0.0.1"
#define DEFAULT_LOCAL_PORT   4444
#define DEFAULT_QEMU_PORT    4445
#define RX_WORKER_POLL_TIMEOUT_MS 100
#define MAX_FRAME_SIZE_BYTES 65536
#define SO_RECVBUF_BYTES 4 * 1024 * 1024
#define SO_SENDBUF_BYTES 4 * 1024 * 1024

// ---------------------------------------------------------------------------
// VsiQemuRxFlow
//
// Controls how inbound Ethernet frames (QEMU -> FabricServer) are drained.
// Set via VsiQemuGatewayConfig::rxFlow; copied into VsiQemuConfig by the
// ethGateway constructor.
//
//   InlineRx    : qemuStepThread polls both syncFd and rxFd directly in a
//                 single poll() call. No background RX thread; zero heap
//                 allocation per frame; no queue. Lowest per-frame RX latency.
//                 Trade-off: kernel SO_RCVBUF is the only burst buffer while
//                 wait(T) runs. Suitable for low-to-moderate RX rates.
//   AsyncDrain  : Background OS thread (qemuRxThread) enqueues frames;
//                 a bridge-owned SC_THREAD (flushToFabricThread) drains the
//                 queue whenever an async_event fires. qemuStepThread only
//                 drives the SYNC protocol (no consumedTime accounting).
//   PolledDrain : Background OS thread (qemuRxThread) enqueues frames;
//                 qemuStepThread drains the queue at poll-timeout boundaries
//                 and pre/post SYNC. consumedTime accounting applies.
// ---------------------------------------------------------------------------
enum class VsiQemuRxFlow {
    INLINE_RX,    // Flow A (default): qemuStepThread polls both fds directly
    ASYNC_DRAIN,  // Flow B: rxWorker + bridge SC_THREAD drained by async_event
    POLLED_DRAIN  // Flow C: rxWorker + qemuStepThread poll-timeout drain
};

// QEMU bridge configuration (relay mode)
// The bridge is a transparent pass-through between a QEMU UDP socket and the
// VSI FabricServer. No application-layer protocol knowledge is required.
struct VsiQemuConfig {
    // UDP endpoint addresses. bindAddress is the VSI/Fabric server address;
    // qemuAddress is the address of host machine on which the QEMU VP is running.
    // Both default to loopback for a local QEMU VP.
    std::string     bindAddress;
    std::string     qemuAddress;
    int             localPort;       // Bridge bind port (QEMU sends here)
    int             qemuPort;        // QEMU bind port (bridge sends here)

    // Addressing used for log output only
    unsigned char   guestMac[ETH_ADDR_NUM_BYTES];     // Guest virtual NIC MAC
    unsigned char   myMacAddress[ETH_ADDR_NUM_BYTES]; // Component MAC address
    unsigned char   myIpAddress[IPV4_ADDR_NUM_BYTES];  // Component IP address


    // RX drain topology. Copied from VsiQemuGatewayConfig::rxFlow.
    VsiQemuRxFlow rxFlow = VsiQemuRxFlow::INLINE_RX;

    // Socket buffer sizes. The kernel caps these at net.core.{rmem,wmem}_max;
    // the actual granted values are logged at connect time.
    int soRcvBufBytes = SO_RECVBUF_BYTES;   // default 4 MB receive buffer
    int soSndBufBytes = SO_SENDBUF_BYTES;   // default 4 MB send buffer
};

//----------------------------------------------------------------------------
// VsiQemuEthernetBridge
//
// Raw Ethernet frame relay between QEMU's -netdev socket (UDP unicast) and
// the VSI FabricServer via VsiEthernetGateway.
//
// The bridge is wired to a VsiEthernetGateway through the ethGateway's generic
// relay API (no QEMU-specific code inside the ethGateway):
//
//   QEMU -> FabricServer: RX thread receives raw frames from the QEMU UDP socket
//                  and queues them. A flush worker (TLM yield client in the
//                  RAWC build, an SC_THREAD in the SystemC build) drains the
//                  queue each yield cycle via
//                  VsiEthernetGateway::executeSendOperation(). The ethGateway
//                  is configured (via setUseNonBlockingTxForRaw(true)) to
//                  use non-blocking TLM transport on the TX path.
//
//   FabricServer -> QEMU: VsiEthernetGateway calls the relay callback registered
//                  via registerRxRelayCallback() for every accepted RX
//                  frame; the bridge's callback adapter forwards the frame
//                  to QEMU via sendFrameToQemu() / the UDP socket.
//
// No protocol parsing, no frame construction, no checksums - pure relay.
//----------------------------------------------------------------------------
class VsiQemuEthernetBridge
#ifdef VSI_SYSTEM_C_CLIENT
    : public sc_module
#endif
{
public:
    //----------------------------------------------------------
    // Construction / Destruction
    //----------------------------------------------------------
#ifdef VSI_SYSTEM_C_CLIENT
    SC_HAS_PROCESS(VsiQemuEthernetBridge);
    VsiQemuEthernetBridge(sc_module_name name, const VsiQemuConfig& qemuConfig);
#else
    explicit VsiQemuEthernetBridge(const VsiQemuConfig& qemuConfig);
#endif
    ~VsiQemuEthernetBridge();

    // Non-copyable, non-movable
    VsiQemuEthernetBridge(const VsiQemuEthernetBridge&) = delete;
    VsiQemuEthernetBridge& operator=(const VsiQemuEthernetBridge&) = delete;

    //----------------------------------------------------------
    // Connection lifecycle
    //----------------------------------------------------------

    // Open UDP socket, bind to localPort, start RX thread.
    // Returns true on success.
    bool connectToQemu();

    // Close socket and stop RX thread.
    void disconnectFromQemu();

    // Check connection state.
    bool isConnected() const;

    //----------------------------------------------------------
    // Relay API
    //----------------------------------------------------------

    // Attach to a VsiEthernetGateway instance.
    //
    // This wires both relay directions using the ethGateway's generic API
    // (registerRxRelayCallback + setUseNonBlockingTxForRaw); the ethGateway
    // itself remains protocol-agnostic.
    //
    // RAWC TLM build: also accepts a TLM session pointer to register a
    // yield client and start the internal flush worker std::thread.
    // SystemC build: starts an SC_THREAD flush worker (no session needed).
    //
    // Must be called before connectToQemu() if QEMU -> FabricServer relay is needed.
    void attachToGateway(VsiEthernetGateway* gw
#ifndef NON_TLM_BASED_ETH
#ifndef VSI_SYSTEM_C_CLIENT
        , RawcTlmApi::RawcTlmApiThreaded* session
#endif
#endif
    );

    // Forward a raw Ethernet frame from the FabricServer to QEMU.
    // Invoked by the relay callback adapter (registered with the ethGateway)
    // when a frame arrives from the FabricServer (FabricServer -> QEMU direction).
    // Thread-safe.
    void sendFrameToQemu(XlEtherPacketSnooper::EtherPacket* packet, unsigned numBytes);

    // Drain all queued QEMU frames to the VSI FabricServer.
    // Called internally by the flush worker each yield cycle.
    // Returns true if at least one frame was forwarded.
    bool flushToFabricServer();

    // Check if there are queued frames waiting to be flushed.
    // Lockless: reads std::atomic<size_t> queueDepth — safe to call from
    // qemuStepThread's hot poll path without taking the queue mutex.
    bool hasQueuedFrames();

    // Stop the internal flush worker.
    // Safe to call multiple times; second call is a no-op.
    void stopFlushWorker();

    // ---- InlineRx helpers (VsiQemuRxFlow::InlineRx only) ----

    // Non-blocking single-frame recv from qemuSocketFd into the per-instance
    // rxScratchBuf, appends the CRC32 FCS, and enqueues the frame.
    // Returns true if a frame was received and enqueued.
    // On a hard recvfrom() error (not EAGAIN/EINTR) sets rxWorkerFailed.
    // Safe to call only from qemuStepThread (single consumer).
    bool recvOneFrameToBuffer();

    // Returns the raw UDP socket fd so qemuStepThread can include it
    // in a two-fd poll() alongside the sync channel fd.
    int getQemuRxFd() const { return qemuSocketFd; }

    // Returns true if qemuRxThread (AsyncDrain/PolledDrain) exited due to
    // a non-recoverable recvfrom() error. Polled by qemuStepThread.
    bool getRxWorkerFailed() const
    {
        return rxWorkerFailed.load(std::memory_order_acquire);
    }


private:
    //----------------------------------------------------------
    // Static callback registered with VsiEthernetGateway via
    // registerRxRelayCallback().  Invoked by the ethGateway every time a frame
    // is received from the VSI FabricServer (FabricServer -> QEMU direction); recovers
    // the bridge instance from `context` and forwards the frame to QEMU
    // through sendFrameToQemu().
    //----------------------------------------------------------
    static void forwardFabricFrameToQemuCallback(XlEtherPacketSnooper::EtherPacket* packet,
                                                 unsigned numBytes,
                                                 void* context);

    //----------------------------------------------------------
    //  Initialization logging (called from the constructor)  
    //----------------------------------------------------------
    void initializeLogging();

    //----------------------------------------------------------
    // Configuration
    //----------------------------------------------------------
    VsiQemuConfig qemuConfig;

    //----------------------------------------------------------
    // QEMU socket management
    //----------------------------------------------------------
    int  qemuSocketFd;
    struct sockaddr_in qemuPeerAddr;
    std::atomic<bool> isQemuConnected;

    //----------------------------------------------------------
    // Gateway reference (QEMU -> FabricServer path)
    //----------------------------------------------------------
    VsiEthernetGateway* ethGateway;
    std::atomic<bool> isTerminated{false};

#ifndef NON_TLM_BASED_ETH
    //----------------------------------------------------------
    // Flush worker 
    //
    //   AsyncDrain + SystemC build: flushWorkerThread() is an SC_THREAD
    //     registered at construction (only when rxFlow == AsyncDrain).
    //     Waits on rxFrameNotifier (async_event) fired by qemuRxThread.
    //   RAWC TLM build: flushWorkerThread() runs as a std::thread yield
    //     client.
    //----------------------------------------------------------
    void flushWorkerThread();
#ifdef VSI_SYSTEM_C_CLIENT
    // Only allocated when rxFlow == AsyncDrain.
    async_event* rxFrameNotifier;
#else
    RawcTlmApi::RawcTlmApiThreaded* dSession;
    std::thread flushWorkerHandle;
#endif
#endif

    //----------------------------------------------------------
    // RX thread (OS-level UDP poller; AsyncDrain and PolledDrain only)
    //----------------------------------------------------------
    std::thread rxThreadHandle;
    void qemuRxThread();

    //----------------------------------------------------------
    // Step-synchronised frame queue (QEMU -> FabricServer)
    // Used by AsyncDrain and PolledDrain flows.
    // InlineRx uses recvOneFrameToBuffer() + rxScratchBuf instead.
    //----------------------------------------------------------
    std::mutex  rxBufferMutex;
    std::queue<std::vector<uint8_t>> rxFrameQueue;  // queued frames (with FCS appended)

    // Lockless depth counter. Incremented inside rxBufferMutex on every
    // enqueue (qemuRxThread / recvOneFrameToBuffer); decremented on every
    // dequeue (flushToFabricServer). Allows hasQueuedFrames() to be lock-free.
    std::atomic<size_t> queueDepth{0};

    // Set by qemuRxThread on a non-recoverable recvfrom() error.
    // Polled by qemuStepThread to trigger a clean simulation shutdown.
    std::atomic<bool> rxWorkerFailed{false};

    // Per-instance scratch buffer for InlineRx path (recvOneFrameToBuffer).
    // MAX_FRAME_SIZE_BYTES bytes covers the maximum Ethernet frame + FCS headroom.
    uint8_t rxScratchBuf[MAX_FRAME_SIZE_BYTES];

    //----------------------------------------------------------
    // Logging
    //----------------------------------------------------------
#ifdef DEBUG
    uint64_t txFrameCount;
    uint64_t rxFrameCount;
    uint64_t txDropCount;
#endif
};

#endif // _VsiQemuEthernetBridge_h
