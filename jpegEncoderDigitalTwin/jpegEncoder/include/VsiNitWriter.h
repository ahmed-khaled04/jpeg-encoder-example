//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2025 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#include <stdint.h>
#include <stdio.h>
#include <iostream>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
    #include <windows.h>
    #include <process.h>
#else
    #include <unistd.h>
    #include <sys/stat.h>
    #include <fcntl.h>
    #include <errno.h>
    #include <signal.h>
#endif

#include "VsiCommon.h"
#include "VsiLoggerHelperFunctions.h"
#include "VsiPipe.h"

// Exit request flag for NIT writer thread (used by VsiSimCtrlCmdExec to signal exit)
extern bool isWriterExitRequested;

// Initialize the named pipe for IPC logging
void initializePipe();

// Main loop for NIT writer
void* mainNitLoop(void*);

void mergeTemporaryFiles();

void handleExitString();