//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2026 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef VsiQemuGateway_h
#define VsiQemuGateway_h


#include <systemc.h>
#include <atomic>
#include <cstdint>
#include <string>

#include "VsiQemuEthernetBridge.h"
#include "VsiQemuSyncChannel.h"

#include "XlSyscTimeAdvancer.h"


#define DEFAULT_SYNC_PORT    5555
#define DEFAULT_SYNC_TIMEOUT_SEC 60
#define DEFAULT_POLL_TIMEOUT_MS 10
#define DEFAULT_HANDSHAKE_YIELD_NS 200


// Portable conversion: sc_time to uint64_t nanoseconds
static inline unsigned long long scTimeToNs(const sc_core::sc_time& t) {
    return static_cast<unsigned long long>(t / sc_core::sc_time(1, sc_core::SC_NS));
}

// ---------------------------------------------------------------------------
// VsiQemuGatewayConfig
//
// All QEMU-specific parameters in one struct with safe defaults.
// Pass a customised instance to the VsiQemuGateway constructor; otherwise
// the defaults match the existing FabricServer hard-coded values.
// ---------------------------------------------------------------------------
struct VsiQemuGatewayConfig {
    // UDP unicast data plane (QEMU -netdev socket transport)
    // bindAddress is the VSI/Fabric server address; qemuAddress is the
    // host address of the machine running the QEMU VP. Loopback is the local
    // QEMU default.
    std::string bindAddress   = DEFAULT_HOST_ADDRESS;
    std::string qemuAddress   = DEFAULT_HOST_ADDRESS;
    uint16_t    localPort     = DEFAULT_LOCAL_PORT;   // bridge binds here; QEMU sends here
    uint16_t    qemuPort      = DEFAULT_QEMU_PORT;   // QEMU binds here; bridge sends here

    // TCP sync channel
    uint16_t    syncPort     = DEFAULT_SYNC_PORT;

    // Behaviour
    bool            syncEnabled    = true;
    int             syncTimeoutSec = DEFAULT_SYNC_TIMEOUT_SEC;

    // ---- Time-notation (SYNC T / SYNC_DONE) integration ----
    //
    // pollTimeoutMs   : bounded poll() timeout used by qemuStepThread when
    //                  waiting for the next "SYNC <T>\n" from QEMU. Between
    //                  SYNCs the SC kernel is deliberately frozen (BIO
    //                  pattern); this timeout is the upper bound on how
    //                  long it takes qemuStepThread to observe a
    //                  requestTermination() call.
    // handshakeYieldNs: SC time advanced by qemuStepThread between the
    //                  SIM_START/READY handshake and the first blocking
    //                  poll on the sync fd. Required so simCtrlMainThread
    //                  can print the VSISim> prompt and receive user
    //                  commands before the SC kernel freezes.
    // rxFlow          : Selects the RX drain topology. See VsiQemuRxFlow.
    int           pollTimeoutMs    = DEFAULT_POLL_TIMEOUT_MS;
    uint64_t      handshakeYieldNs = DEFAULT_HANDSHAKE_YIELD_NS;
    VsiQemuRxFlow rxFlow           = VsiQemuRxFlow::INLINE_RX;

    // Socket buffer sizes forwarded to VsiQemuConfig.
    // The kernel caps these at net.core.{rmem,wmem}_max;
    // the actual granted values are logged at bridge connect time.
    int soRcvBufBytes = SO_RECVBUF_BYTES;   // default 4 MB receive buffer
    int soSndBufBytes = SO_SENDBUF_BYTES;   // default 4 MB send buffer
};

// ---------------------------------------------------------------------------
// VsiQemuGateway
//
// SC module that bundles VsiEthernetGateway + VsiQemuEthernetBridge +
// VsiQemuSyncChannel into a single object.
//
// The conduit-name constructor parameters (txConduitId / rxConduitId) follow
// the same contract as VsiEthernetGateway so that vsiBuild can generate the
// instantiation code identically to any other FabricServer client.
//
//
// Time-notation protocol (SYNC T / SYNC_DONE):
//   The guest issues "SYNC <T>" whenever it wants T ns of VSI (SC) time to
//   pass. qemuStepThread reads the SYNC (blocking POSIX poll+recv inside
//   the SC_THREAD - SC kernel is frozen until QEMU speaks), drains any
//   queued RX frames to the FabricServer, does wait(T, SC_NS) so VSI components
//   and simCtrlMainThread can run for T ns, drains RX again, then sends
//   "SYNC_DONE" to release the guest for its next iteration.
// ---------------------------------------------------------------------------
class VsiQemuGateway : public sc_module {
    SC_HAS_PROCESS(VsiQemuGateway);
public:
    // txConduitId / rxConduitId are the UVMC conduit names that vsiBuild
    // generates for each client port (e.g. "txEtherFrameConduit1").
    VsiQemuGateway(sc_module_name              name,
                   const char*                 txConduitId,
                   const char*                 rxConduitId,
                   unsigned char*              macAddress,
                   unsigned char*              ipAddress,
                   const VsiQemuGatewayConfig& config = VsiQemuGatewayConfig{});

    ~VsiQemuGateway();

    // Non-copyable, non-movable
    VsiQemuGateway(const VsiQemuGateway&) = delete;
    VsiQemuGateway& operator=(const VsiQemuGateway&) = delete;

    // Accessors - VSI naming: get prefix, no trailing underscores
    VsiQemuSyncChannel*    getSyncChannel()  { return syncChannel; }
    VsiQemuEthernetBridge* getBridge()       { return qemuBridge;  }
    VsiEthernetGateway*    getEthGateway()   { return ethGateway;  }

    // Returns true when the sync channel connected successfully during
    // construction.  False means free-running mode (no time-notation sync).
    bool isSyncEnabled() const { return syncEnabled; }

    // Requests qemuStepThread to exit at the next poll timeout (upper
    // bound = qemuConfig.pollTimeoutMs). Called by VsiSimCtrl on user
    // EXIT or watchdog timeout. Safe to call from any thread and at any
    // point in the simulation lifecycle.
    void requestTermination();


    // ---------------------------------------------------------------------------
    // No-op raw Ethernet RX callback registered with VsiEthernetGateway.
    // In raw/bridge-only mode the gateway itself does not process received frames;
    // VsiQemuEthernetBridge has already relayed the frame to QEMU before this
    // callback fires.
    // ---------------------------------------------------------------------------
    static void rawEthernetRxNoOp(unsigned char* /*payload*/,
                                   unsigned char* /*destMacAddress*/,
                                   unsigned       /*numBytes*/,
                                   void*          /*context*/)
    {
        // intentionally empty — VsiQemuEthernetBridge handles frame relay
    }

private:
    // Owns the entire QEMU time-notation protocol using blocking POSIX I/O
    // inside an SC_THREAD.  Between SYNCs the SC kernel is intentionally
    // frozen - the only unfreezing events are (a) the guest sending
    // "SYNC <T>", (b) the poll() timeout expiring so we can re-check
    // terminationRequested, or (c) an OS-level socket error.
    // Dispatches to one of the three inner loops below based on rxFlow.
    void qemuStepThread();

    // ---- Inner loops — one per VsiQemuRxFlow value ----
    //
    // InlineRx (Flow A): two-fd poll on both syncFd and rxFd each iteration.
    //   RX frames are received, FCS-appended, and injected inline; their SC
    //   time cost is credited to consumedTime against the next SYNC's wait(T).
    void runInlineRxLoop();

    // AsyncDrain (Flow B): poll syncFd only. RX is handled entirely by the
    //   bridge's qemuRxThread + flushToFabricThread SC_THREAD.
    //   No consumedTime accounting (flushToFabricThread runs during wait(T)).
    void runSyncOnlyLoop();

    // PolledDrain (Flow C): poll syncFd only; drain queue on poll-timeout and
    //   pre/post SYNC. Behaviorally identical to the original implementation.
    //   consumedTime accounting applies.
    void runPolledDrainLoop();

    std::atomic<bool> terminationRequested{false};
    
    VsiQemuGatewayConfig    qemuConfig;
    VsiEthernetGateway*     ethGateway;
    VsiQemuEthernetBridge*  qemuBridge;
    VsiQemuSyncChannel*     syncChannel;
    bool                    syncEnabled;
};

#endif // VsiQemuGateway_h
