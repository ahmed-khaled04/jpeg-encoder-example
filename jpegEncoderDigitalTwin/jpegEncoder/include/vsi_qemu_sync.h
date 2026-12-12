//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2026 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef VSI_QEMU_SYNC_H
#define VSI_QEMU_SYNC_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// ---------------------------------------------------------------------------
// Opaque context — allocated by vsi_sync_init(), freed by vsi_sync_close().
// ---------------------------------------------------------------------------
typedef struct vsi_sync_ctx vsi_sync_ctx;

// ---------------------------------------------------------------------------
// Return status codes
// ---------------------------------------------------------------------------
typedef enum {
    VSI_SYNC_OK = 0,           // Success
    VSI_SYNC_ERR_OPEN,         // Failed to open sync device
    VSI_SYNC_ERR_HANDSHAKE,    // Handshake (SIM_START/READY) failed
    VSI_SYNC_ERR_TIMEOUT,      // No message received within timeout_ms
    VSI_SYNC_ERR_DISCONNECTED, // Write to sync device failed (host closed)
    VSI_SYNC_ERR_PROTOCOL,     // Unexpected message format
    VSI_SYNC_QUIT_RECEIVED,    // FabricServer sent QUIT — simulation ending
    VSI_SYNC_ERR_STATE,        // API called in an invalid protocol state
} vsi_sync_status;


// ---------------------------------------------------------------------------
// Configuration passed to vsi_sync_init()
// ---------------------------------------------------------------------------
typedef struct {
    const char* sync_device; // virtio-serial device, e.g. "/dev/vport2p1"
    int         timeout_ms;  // per-message timeout in ms
                             //   -1 = blocking (recommended)
                             //    0 = non-blocking (returns immediately
                             //        if no data)
                             //   >0 = timeout in milliseconds
    bool        verbosity;     // false = errors/warnings only;
                               // true = errors/warnings + lifecycle info on stdout
} vsi_sync_config;

// ---------------------------------------------------------------------------
// vsi_sync_init
//
// Opens the sync device and allocates a context.
// Returns NULL on failure (device not found or open error).
//
// The context is not yet synchronised with the FabricServer. Call
// vsi_qemu_connect() explicitly before calling vsi_sync_advance().
// ---------------------------------------------------------------------------
vsi_sync_ctx* vsi_sync_init(const vsi_sync_config* config);

// ---------------------------------------------------------------------------
// vsi_qemu_connect
//
// Performs the explicit startup handshake: waits for "SIM_START\n", sends
// "READY\n", and marks the context ready for synchronization.
// This function must be called once after vsi_sync_init() and before
// vsi_sync_advance(). It may block according to timeout_ms.
// ---------------------------------------------------------------------------
vsi_sync_status vsi_qemu_connect(vsi_sync_ctx* ctx);

// ---------------------------------------------------------------------------
// vsi_sync_advance   (time-notation protocol: SYNC T / SYNC_DONE)
//
// Advance the sync protocol by one iteration of the guest's cadence loop.
//
// Wire protocol between guest and host FabricServer:
//   1. Guest sends "SYNC <elapsed_ns>\n" (decimal ASCII
//      nanoseconds), then blocks on the sync socket until it receives
//      "SYNC_DONE\n" or "QUIT\n" from the host.
//
// Between SYNC and SYNC_DONE, VSI (SystemC) advances SC time by exactly
// elapsed_ns. The guest kernel is NOT paused during this window — only the
// guest userspace thread that called vsi_sync_advance is blocked on read().
// Network sockets keep operating on the guest side.
//
// Parameters:
//   ctx        : context returned by vsi_sync_init(), after a successful
//                vsi_qemu_connect() call.
//   elapsed_ns : wall time consumed by the guest since the previous SYNC.
//                Should be > 0 on steady-state calls; a value of 0 is legal
//                but wastes a round-trip.
//
// Returns:
//   VSI_SYNC_OK                : SYNC_DONE received, guest may proceed
//   VSI_SYNC_QUIT_RECEIVED     : simulation ending, caller should call
//                                vsi_sync_close() and exit
//   VSI_SYNC_ERR_STATE         : vsi_qemu_connect() has not completed
//   VSI_SYNC_ERR_TIMEOUT       : no SYNC_DONE within timeout_ms
//                                (only when timeout_ms >= 0)
//   VSI_SYNC_ERR_DISCONNECTED  : connection lost
// ---------------------------------------------------------------------------
vsi_sync_status vsi_sync_advance(vsi_sync_ctx* ctx, uint64_t elapsed_ns);

// ---------------------------------------------------------------------------
// vsi_sync_close
//
// Notifies the FabricServer that the guest is exiting (best-effort),
// closes the device, and frees the context.
// Safe to call with a NULL pointer.
// ---------------------------------------------------------------------------
void vsi_sync_close(vsi_sync_ctx* ctx);

#ifdef __cplusplus
}
#endif

#endif // VSI_QEMU_SYNC_H
