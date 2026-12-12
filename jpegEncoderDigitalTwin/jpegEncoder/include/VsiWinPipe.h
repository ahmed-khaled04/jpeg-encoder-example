//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2025 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//
#ifndef VSI_WIN_PIPE_H
#define VSI_WIN_PIPE_H

#include "VsiPipe.h"

#include <vector>
#include <pthread.h>

//___________________                                         __________________
// class VsiWinPipe  \_______________________________________/ loaali78 24-11-25
//----------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Title: class VsiWinPipe: Windows pipe implementation
// ---------------------------------------------------------------------------
//
// The ~class VsiWinPipe~ provides Windows-specific implementation for
// pipe communication using Named Pipes with support for multiple client
// instances.
//----------------------------------------------------------------------------
class VsiWinPipe : public VsiPipe {
public:
    VsiWinPipe(const char* pipeName);
    virtual ~VsiWinPipe();

    virtual bool openClient(OpenMode mode, bool blocking = true) override;
    virtual bool openServer(OpenMode mode, bool blocking = true, bool allowMultipleInstances = false) override;
    virtual bool waitForConnection() override;
    virtual ssize_t read(void* buffer, size_t size, PIPE_HANDLE specificPipe = INVALID_HANDLE_VALUE) override;
    virtual ssize_t write(const void* buffer, size_t size) override;
    virtual void close() override;
    virtual PIPE_HANDLE isDataAvailable() override;
    virtual bool setNonBlocking() override;
    virtual std::string getCurrentWorkingDir() override;

private:
    std::vector<PIPE_HANDLE> dClientPipes;
    bool dTerminateAcceptThread;
    pthread_t dAcceptThread;
};

#endif // VSI_WIN_PIPE_H
