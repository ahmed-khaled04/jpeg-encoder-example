//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2023 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiTlmCommon_h
#define _VsiTlmCommon_h

#include "VsiCommon.h"

#ifdef VSI_RAWC_TLM
using namespace tlm_rawc;
#else
using namespace tlm;
#endif

namespace VsiTlmCommon {

    inline void errorOnTransportSyncStatus(
        char* messageBuffer,
        const char *functionName,
        const char *socketName,
        tlm_sync_enum expectedSyncStatus,
        tlm_sync_enum actualSyncStatus,
        int line, const char *file)
    {
        const char *expectedSyncStatusStr;
        const char *actualSyncStatusStr;
        switch( expectedSyncStatus ){
            case TLM_ACCEPTED:
                expectedSyncStatusStr = "TLM_ACCEPTED"; break;
            case TLM_UPDATED:
                expectedSyncStatusStr = "TLM_UPDATED"; break;
            case TLM_COMPLETED:
                expectedSyncStatusStr = "TLM_COMPLETED"; break;
            default:
                expectedSyncStatusStr = "UNKNOWN SYNC STATUS"; break;
        }
        switch( actualSyncStatus ){
            case TLM_ACCEPTED:
                actualSyncStatusStr = "TLM_ACCEPTED"; break;
            case TLM_UPDATED:
                actualSyncStatusStr = "TLM_UPDATED"; break;
            case TLM_COMPLETED:
                actualSyncStatusStr = "TLM_COMPLETED"; break;
            default:
                actualSyncStatusStr = "UNKNOWN SYNC STATUS"; break;
        }
        sprintf( messageBuffer,
            "%s: sync status error on on transport socket '%s' "
            "expectedSyncStatus=%s actualSyncStatus=%s [line #%d of '%s'].\n",
            functionName, socketName,
            expectedSyncStatusStr, actualSyncStatusStr, line, file );
    }


    inline void errorOnTransportStatus(
        char* messageBuffer,
        const char *functionName,
        const char *socketName,
        tlm_response_status expectedStatus,
        tlm_response_status actualStatus,
        int line, const char *file)
    {
        const char *expectedStatusStr;
        const char *actualStatusStr;
        switch( expectedStatus ){
            case TLM_OK_RESPONSE:
                expectedStatusStr = "TLM_OK_RESPONSE";
                break;
            case TLM_INCOMPLETE_RESPONSE:
                expectedStatusStr = "TLM_INCOMPLETE_RESPONSE";
                break;
            case TLM_GENERIC_ERROR_RESPONSE:
                expectedStatusStr = "TLM_GENERIC_ERROR_RESPONSE";
                break;
            case TLM_ADDRESS_ERROR_RESPONSE:
                expectedStatusStr = "TLM_ADDRESS_ERROR_RESPONSE";
                break;
            case TLM_COMMAND_ERROR_RESPONSE:
                expectedStatusStr = "TLM_COMMAND_ERROR_RESPONSE";
                break;
            case TLM_BURST_ERROR_RESPONSE:
                expectedStatusStr = "TLM_BURST_ERROR_RESPONSE";
                break;
            case TLM_BYTE_ENABLE_ERROR_RESPONSE:
                expectedStatusStr = "TLM_BYTE_ENABLE_ERROR_RESPONSE";
                break;
            default: expectedStatusStr = "UNKNOWN STATUS"; break;
        }
        switch( actualStatus ){
            case TLM_OK_RESPONSE:
                actualStatusStr = "TLM_OK_RESPONSE";
                break;
            case TLM_INCOMPLETE_RESPONSE:
                actualStatusStr = "TLM_INCOMPLETE_RESPONSE";
                break;
            case TLM_GENERIC_ERROR_RESPONSE:
                actualStatusStr = "TLM_GENERIC_ERROR_RESPONSE";
                break;
            case TLM_ADDRESS_ERROR_RESPONSE:
                actualStatusStr = "TLM_ADDRESS_ERROR_RESPONSE";
                break;
            case TLM_COMMAND_ERROR_RESPONSE:
                actualStatusStr = "TLM_COMMAND_ERROR_RESPONSE";
                break;
            case TLM_BURST_ERROR_RESPONSE:
                actualStatusStr = "TLM_BURST_ERROR_RESPONSE";
                break;
            case TLM_BYTE_ENABLE_ERROR_RESPONSE:
                actualStatusStr = "TLM_BYTE_ENABLE_ERROR_RESPONSE";
                break;
            default: actualStatusStr = "UNKNOWN STATUS"; break;
        }
        sprintf( messageBuffer,
            "%s: status error on on transport socket '%s' "
            "expectedStatus=%s actualStatus=%s [line #%d of '%s'].\n",
            functionName, socketName,
            expectedStatusStr, actualStatusStr, line, file );
    }

    inline void errorOnTransportPhase(
        char* messageBuffer,
        const char *functionName,
        const char *socketName,
        tlm_phase expectedPhase,
        tlm_phase actualPhase,
        int line, const char *file )
    {
        const char *expectedPhaseStr;
        const char *actualPhaseStr;
        switch( expectedPhase ){
            case UNINITIALIZED_PHASE:
                expectedPhaseStr = "UNINITIALIZED_PHASE"; break;
            case BEGIN_REQ:  expectedPhaseStr = "BEGIN_REQ";  break;
            case END_REQ:    expectedPhaseStr = "END_REQ";    break;
            case BEGIN_RESP: expectedPhaseStr = "BEGIN_RESP"; break;
            case END_RESP:   expectedPhaseStr = "END_RESP";   break;
            default: expectedPhaseStr = "UNINITIALIZED_PHASE"; break;
        }
        switch( actualPhase ){
            case UNINITIALIZED_PHASE:
                actualPhaseStr = "UNINITIALIZED_PHASE"; break;
            case BEGIN_REQ:  actualPhaseStr = "BEGIN_REQ";  break;
            case END_REQ:    actualPhaseStr = "END_REQ";    break;
            case BEGIN_RESP: actualPhaseStr = "BEGIN_RESP"; break;
            case END_RESP:   actualPhaseStr = "END_RESP";   break;
            default: actualPhaseStr = "UNINITIALIZED_PHASE"; break;
        }
        sprintf( messageBuffer,
            "%s: phase error on transport socket '%s' "
            "expectedPhase=%s actualPhase=%s [line #%d of '%s'].\n",
            functionName, socketName,
            expectedPhaseStr, actualPhaseStr, line, file );
    }

}

#endif //_VsiTlmCommon_h

