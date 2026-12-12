//--------------------------------------------------------------------------//
// Siemens EDA                                                              //
// Unpublished work. (C) Copyright 2024 Siemens                             //
//                                                                          //
// This material contains trade secrets or otherwise confidential           //
// information owned by Siemens Industry Software Inc. or its affiliates    //
// (collectively, "SISW"), or its licensors. Access to and use of this      //
// information is strictly limited as set forth in the Customer's           //
// applicable agreements with SISW.                                         //
//--------------------------------------------------------------------------//
    
#ifndef _VsiSimCtrlInputParser_h_
#define _VsiSimCtrlInputParser_h_

#include <csignal>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>

#ifdef _WIN32
    #include <windows.h>
    #include <process.h>
#else
    #include <fcntl.h>
    #include <sys/stat.h>
    #include <unistd.h>
    #include <spawn.h>
#endif

#include "VsiPipe.h"
#include "VsiCommon.h"
#include "VsiLoggerHelperFunctions.h"

extern volatile sig_atomic_t interruptReceived;
extern volatile bool userEnteredExitCommand;
extern volatile bool vsiRouteInterfaceExceptionOccured;
extern bool stopRequested;
extern bool stopThread;

struct VsiSimCtrlParsedCommand
{
  int commandId;
  std::string sInputArg0;
  float nInputArg1;
};

// VsiSimInputParser definitions
#define MAX_NUM_PASSED_ARGS 4
#define CMD_FILE_KEY_INDEX 1
#define CMD_FILE_PATH_INDEX 2
#define MAX_BUFFER_SIZE 1024

class VsiSimCtrlInputParser {
  public:
    //---------------------------------------------------------
    // Constructor/destructor
    //---------------------------------------------------------
    VsiSimCtrlInputParser(std::string name, std::string commandFilePath);
    ~VsiSimCtrlInputParser();
  private:
    std::string inputFifoPath, outputFifoPath;
    VsiPipe* dVsiInputPipe;
    VsiPipe* dVsiOutputPipe;
    char inputBuffer[MAX_BUFFER_SIZE];
    std::string dCommandFilePath;
  public:
    VsiSimCtrlParsedCommand getNextCmd();
    void sendString(std::string toBeSentMessage);
    bool launchVsiSimInputParser();
#ifdef _WIN32
    bool launchWinVsiSimInputParser();
#else
    bool launchUnixVsiSimInputParser();
#endif
    void initializePipes();


};
#endif // _VsiSimCtrlInputParser_h_