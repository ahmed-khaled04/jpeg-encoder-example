//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2026 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//
#ifndef DMTCP_HELPER_FUNCTIONS_H
#define DMTCP_HELPER_FUNCTIONS_H

#include <cstddef>
#include <cstdint>

#ifndef DMTCP_NOT_PRESENT
#define DMTCP_NOT_PRESENT 3
#endif // DMTCP_NOT_PRESENT

// ---------------------------------------------------------------------------
// DMTCP Helper Functions
//
// Utility functions for DMTCP checkpoint/restart operations.
// These can be used by both DmtcpCheckpointCoordinator (server-side) and
// DmtcpClientHandler (client-side).
// ---------------------------------------------------------------------------

namespace VsiDmtcp {
// ---------------------------------------------------------------------------
// Create checkpoint metadata file
//
// Creates a checkpoint metadata file in the checkpoint directory
// (vsi.sim/_checkpoint) to hold the checkpoint name (or simulation timestamp
// if checkpoint name is not specified (e.g. t1000000ns) and to include
// the checkpoint parameters including the checkpoint files path, making it
// easy to identify which simulation instant each checkpoint image belongs to.
//
// The resulting checkpoint metadata file will have the format:
//   ckpt_<dmtcp_coordinator_server_hash_ID>-<dmtcp_coordinator_server_time_hash_ID>_<checkpoint_name>
//
// @param checkpointName User-provided checkpoint name (or if not specified,
//                       the simulation timestamp will be used as the checkpoint
//                       name in the following format t<currentSimTimeNs>ns)
// @param currentTimeNs Current simulation time in nanoseconds.
//                      Used to log the value in the checkpoint parameters file.
// ---------------------------------------------------------------------------
void createMetadataFile(const char* checkpointName, uint64_t currentTimeNs);

// ---------------------------------------------------------------------------
// Check if a checkpoint directory for the given name already exists
//
// @param checkpointName User-provided checkpoint identifier
// @return true if checkpoint directory exists, false otherwise
// ---------------------------------------------------------------------------
bool isCheckpointExist(const char* checkpointName);

} // namespace VsiDmtcp

#endif // DMTCP_HELPER_FUNCTIONS_H
